// Read timestamps and request actual pictures with the host's QuickTime frameworks.
// No movie window, audio device or network connection is used.
#import <AVFoundation/AVFoundation.h>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>
static void check(bool ok,const char *msg){
    if(!ok){fprintf(stderr,"%s\n",msg);exit(1);}
}
static int64_t units(CMTime t,int32_t scale){
    check(CMTIME_IS_NUMERIC(t),"Non-numeric presentation time");
    return CMTimeConvertScale(t,scale,kCMTimeRoundingMethod_RoundHalfAwayFromZero).value;
}
static void readTrack(AVURLAsset *asset,AVAssetTrack *track,bool video,int frames){
    NSError *err=nil;
    auto reader=[[AVAssetReader alloc] initWithAsset:asset error:&err];
    check(reader!=nil,"Cannot create native asset reader");
    auto out=[[AVAssetReaderTrackOutput alloc] initWithTrack:track outputSettings:nil];
    out.alwaysCopiesSampleData=NO;
    [reader addOutput:out];
    check([reader startReading],"Cannot read source packets");
    std::set<int64_t> pts;
    int scale=video?30000:48000;
    long long count=0;
    while(true){
        CMSampleBufferRef b=[out copyNextSampleBuffer];
        if(!b)break;
        // AVAssetReader can mark range boundaries with empty buffers,
        // including a terminal marker with no numeric timestamp.
        if(CMSampleBufferGetNumSamples(b)==0){
            check(CMSampleBufferGetTotalSampleSize(b)==0,"Media without a sample count");
            CFRelease(b);continue;
        }
        pts.insert(units(CMSampleBufferGetPresentationTimeStamp(b),scale));
        count+=CMSampleBufferGetNumSamples(b);
        CFRelease(b);
    }
    check(reader.status==AVAssetReaderStatusCompleted,"Native media read did not finish");
    check(!pts.empty(),"Empty track");
    auto range=track.timeRange;
    printf("%s track %lld samples, range %.6f + %.6f s, PTS %lld to %lld\n",video?"Video":"Audio",count,
      CMTimeGetSeconds(range.start),CMTimeGetSeconds(range.duration),(long long)*pts.begin(),(long long)*pts.rbegin());
    check(units(range.start,scale)==0,"Native track start offset");
    check(std::abs(CMTimeGetSeconds(range.duration)-frames*1001./30000.)<.002,"Unexpected native track duration");
    if(video){
        check((int)pts.size()==frames,"Video sample count");
        int i=0;
        for(auto t:pts)check(t==1001LL*i++,"Presentation timestamps shifted");
    }
}
static void readPcm(AVURLAsset *asset,AVAssetTrack *track,const char *dest){
    NSError *err=nil;
    auto reader=[[AVAssetReader alloc] initWithAsset:asset error:&err];
    check(reader!=nil,"Cannot open sound reader");
    auto out=[[AVAssetReaderTrackOutput alloc] initWithTrack:track outputSettings:
        @{AVFormatIDKey:@(kAudioFormatLinearPCM),AVLinearPCMIsFloatKey:@YES,
          AVLinearPCMIsNonInterleaved:@NO,AVLinearPCMBitDepthKey:@32}];
    [reader addOutput:out];
    check([reader startReading],"Cannot start audio decode");
    FILE *wave=fopen(dest,"wb");
    check(wave,"Open output failed");
    long long count=0,first=0,last=0,holes=0;
    std::vector<char> scratch;
    while(true)@autoreleasepool{
        CMSampleBufferRef b=[out copyNextSampleBuffer];
        if(!b)break;
        auto ns=CMSampleBufferGetNumSamples(b);
        if(ns>0){
            auto pcm=CMSampleBufferGetDataBuffer(b);
            check(pcm!=nullptr,"No PCM");
            auto words=CMBlockBufferGetDataLength(pcm);
            check(words==ns*8,"Expected stereo float32 samples");
            scratch.resize(words);
            check(CMBlockBufferCopyDataBytes(pcm,0,words,scratch.data())==0,"PCM transfer failed");
            auto pts=units(CMSampleBufferGetPresentationTimeStamp(b),48000);
            if(count==0)first=pts;
            else if(pts!=last)holes++;
            last=pts+ns;
            count+=ns;
            check(fwrite(scratch.data(),1,words,wave)==words,"PCM write failed");
        }
        CFRelease(b);
    }
    check(reader.status==AVAssetReaderStatusCompleted,"Native audio read did not finish");
    check(fclose(wave)==0,"PCM write failed");
    printf("PCM range %lld to %lld samples, %lld samples, %lld discontinuities\n",first,last,count,holes);
    check(first==0&&last==count&&holes==0&&count>0,"PCM timestamps inconsistent");
}
int main(int argc,char **argv){
    @autoreleasepool{
        if(argc<2)return 2;
        int frames=argc>2?atoi(argv[2]):9527;
        NSString *file=[NSString stringWithUTF8String:argv[1]];
        AVURLAsset *a=[AVURLAsset URLAssetWithURL:[NSURL fileURLWithPath:file]
                                       options:@{AVURLAssetPreferPreciseDurationAndTimingKey:@YES}];
        auto v=[a tracksWithMediaType:AVMediaTypeVideo];
        auto s=[a tracksWithMediaType:AVMediaTypeAudio];
        check(a.playable&&v.count==1&&s.count==1,"Need playable native video and sound");
        AVAssetTrack *t=v.firstObject;
        printf("AVFoundation %.0f x %.0f, %.6f frames/s, %.6f s\n",t.naturalSize.width,t.naturalSize.height,
               t.nominalFrameRate,CMTimeGetSeconds(a.duration));
        check((t.naturalSize.width==3840&&t.naturalSize.height==1608)||
              (t.naturalSize.width==1920&&t.naturalSize.height==804),"Unexpected display size");
        readTrack(a,t,true,frames);
        if(argc>3)readPcm(a,s.firstObject,argv[3]);
        readTrack(a,s.firstObject,false,frames);
        auto grab=[[AVAssetImageGenerator alloc] initWithAsset:a];
        grab.requestedTimeToleranceAfter=kCMTimeZero;
        grab.requestedTimeToleranceBefore=kCMTimeZero;
        grab.maximumSize=CGSizeMake(960,402);
        int ok=0;
        std::set<int> sample={0,1,76,139,447,448,530,531,1728,1729,1879,1880,1901,1964,1965,2051,2052,2189,
          2339,2340,2355,2393,2413,2598,2599,2728,3460,3649,4974,5188,5260,
          5383,5419,5548,5549,5705,5820,5821,5960,6014,6070,6078,6098,6122,6130,6131,
          6137,6139,6142,6163,6178,6182,6285,6462,6463,6533,6922,7146,7292,7484,7939,8052,8053,8117,8182,8183,8490,9329,9330,frames-1};
        for(int f:sample)if(f>=0&&f<frames)@autoreleasepool{
            CMTime result=kCMTimeInvalid;NSError *e=nil;
            CGImageRef img=[grab copyCGImageAtTime:CMTimeMake(1001LL*f,30000) actualTime:&result error:&e];
            if(!img){fprintf(stderr,"Native seek at frame %d failed: %s\n",f,e.description.UTF8String);return 1;}
            check(units(result,30000)==f*1001LL,"Native seek returned the wrong picture");
            check(CGImageGetWidth(img)>0&&CGImageGetHeight(img)>0,"No image data");
            CGImageRelease(img);ok++;
        }
        printf("%d exact picture seeks including the first and final frame.\n",ok);
    }
}
