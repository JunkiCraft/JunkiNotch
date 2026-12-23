#include "../junkinotch.wh.cpp"
#include <cstdio>
int main(int argc,char** argv){
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    int failures=0;
    auto expect=[&](const char* label,bool ok){std::printf("%s %s\n",ok?"PASS":"FAIL",label);failures+=!ok;};
    LyricsRequest req{};req.trackKey=L"k";req.title=L"Test Track";req.artist=L"Test Artist";req.album=L"Test Album";req.durationSec=100;req.allowOnline=true;req.lrcRed=true;req.megalobiz=true;
    const std::string exact=R"json({"title":"Test Track","artist":"Test Artist","album":"Test Album","duration":100})json";
    expect("exact lrc.red metadata",AdditionalLyricsMatch(exact,req,true));
    expect("different recording",!AdditionalLyricsMatch(R"json({"title":"Test Track (Live)","artist":"Test Artist","album":"Test Album","duration":100})json",req,true));
    expect("different duration",!AdditionalLyricsMatch(R"json({"title":"Test Track","artist":"Test Artist","duration":106})json",req,false));
    expect("different artist",!AdditionalLyricsMatch(R"json({"title":"Test Track","artist":"Other Artist","duration":100})json",req,false));
    expect("different album",!AdditionalLyricsMatch(R"json({"title":"Test Track","artist":"Test Artist","album":"Other","duration":100})json",req,true));
    expect("unknown duration",!AdditionalLyricsMatch(R"json({"title":"Test Track","artist":"Test Artist"})json",req,false));
    expect("valid isrc",SafeLyricsIsrc("USAT22600134"));
    expect("path traversal rejected",!SafeLyricsIsrc("../abcdefghi"));
    expect("valid sheet link",ValidMegalobizPage(L"https://megalobiz.com/lrc/12/test",L"12"));
    expect("foreign host rejected",!ValidMegalobizPage(L"https://megalobiz.com.evil.test/lrc/12/test",L"12"));
    expect("wrong id link rejected",!ValidMegalobizPage(L"https://megalobiz.com/lrc/13/test",L"12"));
    expect("unclear link rejected",!ValidMegalobizPage(L"https://megalobiz.com/lrc/12/test?q=secret",L"12"));
    const std::string sheet=R"json({"id":12,"title":"Test Track","artist":"Test Artist","duration":100,"url":"https://megalobiz.com/lrc/12/test","lrc":"[ar:Test Artist]\n[ti:Test Track]\n[00:12.00]Synthetic test line one\n[00:44.00]Synthetic test line two\n[01:20.00]Synthetic test line three"})json";
    LyricsTrackData data;
    expect("valid sheet with credit",ParseMegalobizSheet(sheet,req,L"12",data)&&data.sourceLabel==L"Megalobiz"&&data.sourceUrl==L"https://megalobiz.com/lrc/12/test"&&data.lines.size()==3);
    expect("mismatched sheet id rejected",!ParseMegalobizSheet(sheet,req,L"11",data));
    req.allowOnline=false;expect("offline gate",!TryAdditionalLyrics(req,true,data,nullptr,0)&&!TryAdditionalLyrics(req,false,data,nullptr,0));
    req.allowOnline=true;req.lrcRed=false;expect("disabled provider gate",!TryAdditionalLyrics(req,true,data,nullptr,0));
    req.lrcRed=true;std::atomic<uint64_t> seq{2};expect("cancelled request gate",!TryAdditionalLyrics(req,true,data,&seq,1));
    {
    LyricsRequest req{};req.title=L"Test Song";req.artist=L"Lead Artist, Collaborator, Guest";req.album=L"Test Song";req.durationSec=100;req.allowOnline=true;req.trackKey=L"synthetic";
    LyricsTrackData a{};a.status=LyricsStatus::Synced;a.taggedTitle=req.title;a.taggedArtist=L"Collaborator";
    for(int i=0;i<6;++i){LyricLine line;line.timeSec=i*17;line.endTimeSec=i*17+10;line.text=L"synthetic text";line.hasWordTimes=true;line.words={{line.timeSec,L"synthetic",line.timeSec+4},{line.timeSec+4,L"text",line.endTimeSec}};a.lines.push_back(line);}
    expect("complete credited collaborator offered",QrcPossibleRecording(a,req)&&!QrcMatchesRecording(a,req));
    a.taggedArtist=L"Collabora";expect("substring artist refused",!QrcPossibleRecording(a,req));
    a.taggedArtist=L"Unrelated";expect("unrelated artist refused",!QrcPossibleRecording(a,req));
    a.taggedArtist=L"Lead Artist";expect("exact lead credit offered",QrcPossibleRecording(a,req));
    a.taggedTitle=L"Different Song";expect("different title refused",!QrcPossibleRecording(a,req));
    a.taggedTitle=req.title;a.taggedAlbum=L"Other album";expect("different album refused",!QrcPossibleRecording(a,req));
    a.taggedAlbum=L"";a.taggedDuration=125;expect("conflicting duration refused",!QrcPossibleRecording(a,req));
    a.taggedDuration=0;req.title=L"Test Song (Remix)";a.taggedTitle=req.title;expect("different versions never guessed",!QrcPossibleRecording(a,req));
    req.title=L"Test Song";a.taggedTitle=req.title;req.durationSec=160;expect("short timeline refused",!QrcPossibleRecording(a,req));
    req.durationSec=100;a.taggedArtist=req.artist;expect("full credit stays verified path",QrcMatchesRecording(a,req)&&!QrcPossibleRecording(a,req));
    }
    if(argc==2&&std::string(argv[1])=="--live"){
    req.title=L"E85";req.artist=L"Don Toliver";req.album=L"OCTANE";req.durationSec=153;
    bool red=TryAdditionalLyrics(req,true,data,nullptr,0);std::printf("LIVE lrc.red %s (lines=%zu, no contents logged)\n",red?"PASS":"UNVERIFIED",red?data.lines.size():0);
    req.title=L"Bohemian Rhapsody";req.artist=L"Queen";req.album=L"A Night at the Opera";req.durationSec=355;
    bool mega=TryAdditionalLyrics(req,false,data,nullptr,0);std::printf("LIVE Megalobiz %s (lines=%zu, no contents logged)\n",mega?"PASS":"UNVERIFIED",mega?data.lines.size():0);
    failures+=!red;failures+=!mega;
    }
    CoUninitialize();
    return failures?1:0;
}
