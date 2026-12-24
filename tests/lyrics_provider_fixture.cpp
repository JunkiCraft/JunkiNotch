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
    {
        using P=LyricProvider;
        auto make=[](LyricsStatus status,bool word=false){
            LyricsTrackData d;d.status=status;
            if(status==LyricsStatus::Synced||status==LyricsStatus::PossibleMatch){LyricLine l;l.text=L"test";l.hasWordTimes=word;if(word)l.words.resize(2);d.lines.push_back(l);}
            if(status==LyricsStatus::Unsynced)d.plainLines.push_back(L"test");
            return d;
        };
        LyricsRequest autoReq{};autoReq.allowOnline=true;autoReq.better=true;autoReq.unison=true;autoReq.qq=true;autoReq.kugou=true;autoReq.lrcRed=true;autoReq.megalobiz=true;
        std::vector<P> calls;std::vector<P> order{P::Better,P::Unison,P::Red,P::QQ,P::Lrclib,P::Kugou,P::Mega};
        LyricsTrackData best;
        bool cool=false,transient=false,alive=true;int publishes=0;
        auto live=[&]{return alive;};
        auto pub=[&](const LyricsTrackData&){++publishes;return true;};
        auto fetch=[&](P p){calls.push_back(p);LyricsProviderResponse r;
            if(p==P::Better){r.data=make(LyricsStatus::ProviderError);r.transient=true;}
            if(p==P::Lrclib)r.data=make(LyricsStatus::Unsynced);
            if(p==P::QQ)r.data=make(LyricsStatus::PossibleMatch);
            if(p==P::Mega)r.data=make(LyricsStatus::Synced);
            return r;
        };
        expect("automatic continues across all misses and errors",RunAutomaticLyrics(autoReq,best,cool,fetch,live,pub,transient)&&calls==order&&LyricQuality(best)==4&&transient);
        expect("plain then verified timing published, tentative never published",publishes==2);
        calls.clear();best={};publishes=0;transient=false;cool=false;
        auto wordFetch=[&](P p){calls.push_back(p);LyricsProviderResponse r;if(p==P::Red)r.data=make(LyricsStatus::Synced,true);return r;};
        RunAutomaticLyrics(autoReq,best,cool,wordFetch,live,pub,transient);
        expect("stops once verified word timing found",calls==std::vector<P>{P::Better,P::Unison,P::Red}&&LyricQuality(best)==5);
        calls.clear();best={};transient=false;cool=false;
        auto rateFetch=[&](P p){calls.push_back(p);LyricsProviderResponse r;if(p==P::Better){r.backoffBetter=true;r.transient=true;r.data=make(LyricsStatus::RateLimited);}if(p==P::Mega)r.data=make(LyricsStatus::Synced);return r;};
        RunAutomaticLyrics(autoReq,best,cool,rateFetch,live,pub,transient);
        expect("rate-limited host skipped; independent sources still tried",calls==std::vector<P>{P::Better,P::Unison,P::Red,P::Lrclib,P::Mega}&&cool&&LyricQuality(best)==4);
        calls.clear();best={};cool=false;transient=false;autoReq.better=false;autoReq.unison=false;autoReq.qq=false;autoReq.kugou=false;autoReq.lrcRed=false;autoReq.megalobiz=false;
        RunAutomaticLyrics(autoReq,best,cool,fetch,live,pub,transient);
        expect("disabled sources never contacted",calls==std::vector<P>{P::Lrclib});
        autoReq.allowOnline=false;calls.clear();best={};RunAutomaticLyrics(autoReq,best,cool,fetch,live,pub,transient);
        expect("offline automatic sends no requests",calls.empty());
        autoReq.allowOnline=true;autoReq.better=true;autoReq.unison=true;autoReq.qq=true;autoReq.kugou=true;autoReq.lrcRed=true;autoReq.megalobiz=true;calls.clear();best={};cool=false;publishes=0;
        auto cancelled=[&](P p){calls.push_back(p);alive=false;LyricsProviderResponse r;r.data=make(LyricsStatus::Synced,true);return r;};
        expect("song change prevents old result publishing",!RunAutomaticLyrics(autoReq,best,cool,cancelled,live,pub,transient)&&calls.size()==1&&publishes==0&&LyricQuality(best)==0);
        alive=true;calls.clear();best=make(LyricsStatus::Synced);cool=false;publishes=0;
        RunAutomaticLyrics(autoReq,best,cool,fetch,live,pub,transient);
        expect("existing synced line never displaced by error or tentative",calls==std::vector<P>{P::Better,P::Unison,P::Red,P::QQ}&&LyricQuality(best)==4&&publishes==0);
        calls.clear();best={};cool=false;publishes=0;
        auto tentative=[&](P p){calls.push_back(p);LyricsProviderResponse a;if(p==P::QQ)a.data=make(LyricsStatus::PossibleMatch);return a;};
        expect("uncertain QQ survives only as manual candidate",!RunAutomaticLyrics(autoReq,best,cool,tentative,live,pub,transient)&&calls==order&&LyricQuality(best)==2&&publishes==0);
        calls.clear();best={};cool=false;
        auto instr=[&](P p){calls.push_back(p);LyricsProviderResponse r;r.data=make(LyricsStatus::Instrumental);return r;};
        expect("confirmed instrumental stops lookup",RunAutomaticLyrics(autoReq,best,cool,instr,live,pub,transient)&&calls.size()==1&&best.status==LyricsStatus::Instrumental);
    }


    {
        LyricsRequest u;u.title=L"Synthetic Song";u.artist=L"Synthetic Artist";u.album=L"Synthetic Album";u.trackKey=L"unison-fixture";u.durationSec=100;u.allowOnline=true;u.unison=true;
        auto envelope=[&](std::string format,std::string lyrics,std::string artist="Synthetic Artist",std::string video="ABCDEFGHIJK",std::string contributor=std::string(64,'a')){
            return "{\"success\":true,\"data\":{\"song\":\"Synthetic Song\",\"artist\":\""+artist+
                "\",\"album\":\"Synthetic Album\",\"videoId\":\""+video+"\",\"format\":\""+format+
                "\",\"lyrics\":\""+lyrics+"\",\"submitter\":{\"keyId\":\""+contributor+"\",\"displayName\":\"Synthetic curator\"}}}";
        };
        LyricsTrackData d;
        expect("Unison verified plain and both credit links",ParseUnisonLyrics(envelope("plain","synthetic first\\nsynthetic second"),u,d)&&d.status==LyricsStatus::Unsynced&&d.sourceUrl==L"https://unison.betterlyrics.org/song/ABCDEFGHIJK"&&!d.sourceCreditName.empty()&&d.sourceCreditUrl.starts_with(L"https://unison.betterlyrics.org/curator/"));
        expect("Unison line LRC",ParseUnisonLyrics(envelope("lrc","[00:10.00]test first\\n[01:20.00]test last"),u,d)&&d.status==LyricsStatus::Synced&&LyricQuality(d)==4);
        expect("Unison rejects other artist",!ParseUnisonLyrics(envelope("plain","synthetic", "Other Artist"),u,d));
        expect("Unison rejects unsafe video id",!ParseUnisonLyrics(envelope("plain","synthetic","Synthetic Artist","../bad"),u,d));
        expect("Unison rejects invalid contributor id",!ParseUnisonLyrics(envelope("plain","synthetic","Synthetic Artist","ABCDEFGHIJK","not-a-key"),u,d));
        expect("Unison rejects missing approval envelope",!ParseUnisonLyrics(R"({"success":false})",u,d));
        const std::string ttml=R"xml(<tt xmlns="http://www.w3.org/ns/ttml"><body><div><p begin="00:10.000" end="00:20.000">Synthetic line <span>one</span></p><p begin="01:20.000" end="01:25.000">Synthetic line two</p></div></body></tt>)xml";
        auto line=ParseProviderTtml(ttml,u);
        expect("line-only TTML preserves lines without inventing word stamps",ValidLineTimeline(line,u)&&line.lines.size()==2&&!line.lines[0].hasWordTimes&&LyricQuality(line)==4);
        expect("TTML rejects DTD",ParseLineTtml(R"xml(<!DOCTYPE tt SYSTEM 'file:///private'><tt><body><p begin='1s' end='2s'>test</p></body></tt>)xml",u.trackKey).lines.empty());
        bool transient=false;u.allowOnline=false;expect("Unison disabled offline",!TryUnisonLyrics(u,d,nullptr,0,transient));
        LyricsRequest mask{};mask.allowOnline=true;mask.lrclib=false;mask.unison=true;mask.qq=true;
        expect("independent source flags in cache identity",LyricsProviderMask(mask)==72u);
        expect("no LRCLIB request if disabled",!ProviderEligible(LyricProvider::Lrclib,mask,0,false)&&ProviderEligible(LyricProvider::QQ,mask,0,false));
    }


    {
        LyricsTrackData d;d.status=LyricsStatus::Synced;d.sourceLabel=L"Unison";d.sourceUrl=L"https://unison.betterlyrics.org/song/ABCDEFGHIJK";
        d.sourceCreditName=L"A&B";d.sourceCreditUrl=L"https://unison.betterlyrics.org/curator/test";
        auto items=LyricsContextItems(d,true,false);
        expect("credits in contextual menu only",items.size()==3&&items[0].command==407&&items[0].enabled&&items[1].command==408&&items[1].enabled&&items[2].command==410);
        expect("menu escapes author accelerator",items[1].title.find(L"A&&B")!=std::wstring::npos);
        d.status=LyricsStatus::PossibleMatch;d.lines.resize(1);
        items=LyricsContextItems(d,true,true);
        expect("manual QQ and retry available on demand",items.size()==2&&items[0].command==409&&items[1].command==410);
        d.status=LyricsStatus::Loading;items=LyricsContextItems(d,true,false);
        expect("no retry during active loading",items.empty());
        d.status=LyricsStatus::NotFound;items=LyricsContextItems(d,false,false);
        expect("offline no retry",items.empty());
        d.status=LyricsStatus::Synced;d.sourceUrl.clear();d.sourceCreditUrl.clear();d.sourceCreditName.clear();
        items=LyricsContextItems(d,false,false);
        expect("source without homepage is informational",items.size()==1&&!items[0].enabled);
    }

    {
        using P=LyricProvider;LyricsRequest reqFast{};reqFast.allowOnline=true;reqFast.lrclib=false;reqFast.better=true;reqFast.unison=true;
        auto make=[](LyricsStatus status,bool word=false){LyricsTrackData d;d.status=status;
            if(status==LyricsStatus::Synced||status==LyricsStatus::PossibleMatch){LyricLine l;l.text=L"test";l.hasWordTimes=word;if(word)l.words.resize(2);d.lines.push_back(l);}
            if(status==LyricsStatus::Unsynced)d.plainLines.push_back(L"test");return d;};
        LyricsTrackData best;bool transient=false;
        std::atomic<bool> linePublished{false},slowWaiting{false},early{false},aliveFlag{true};std::atomic<int> publishCount{0};
        auto alive=[&]{return aliveFlag.load();};
        auto publish=[&](const LyricsTrackData& data){++publishCount;if(LyricQuality(data)==4){early.store(slowWaiting.load());linePublished.store(true);}return true;};
        auto fetch=[&](P p,std::atomic<uint64_t>* token,uint64_t id){LyricsProviderResponse r;
            if(p==P::Better){slowWaiting=true;const auto start=GetTickCount64();while(!linePublished&&token->load()==id&&GetTickCount64()-start<1200)Sleep(5);
                r.data=make(LyricsStatus::Synced,true);}
            if(p==P::Unison){const auto start=GetTickCount64();while(!slowWaiting&&GetTickCount64()-start<500)Sleep(2);r.data=make(LyricsStatus::Synced);}
            return r;};
        expect("parallel source publishes line before slower provider completes",RunFastLyrics(reqFast,best,false,fetch,alive,publish,transient)&&early&&publishCount==2&&LyricQuality(best)==5);
        reqFast.unison=false;reqFast.qq=true;reqFast.kugou=true;best={};transient=false;
        std::vector<P> calls;std::atomic<int> active{0};std::atomic<bool> overlap{false};
        auto oneHost=[&](P p,std::atomic<uint64_t>*,uint64_t){if(active.fetch_add(1)!=0)overlap=true;calls.push_back(p);Sleep(5);active.fetch_sub(1);return LyricsProviderResponse{};};
        RunFastLyrics(reqFast,best,false,oneHost,alive,publish,transient);
        expect("same-host Better/QQ/KuGou remain sequential",!overlap&&calls==std::vector<P>{P::Better,P::QQ,P::Kugou});
        calls.clear();reqFast.allowOnline=false;RunFastLyrics(reqFast,best,false,oneHost,alive,publish,transient);
        expect("fast mode offline never contacts a provider",calls.empty());
        reqFast.allowOnline=true;reqFast.qq=false;reqFast.kugou=false;publishCount=0;aliveFlag=true;best={};
        auto cancel=[&](P,std::atomic<uint64_t>*,uint64_t){aliveFlag=false;LyricsProviderResponse r;r.data=make(LyricsStatus::Synced,true);return r;};
        expect("rapid track switch discards pending old result",!RunFastLyrics(reqFast,best,false,cancel,alive,publish,transient)&&publishCount==0&&LyricQuality(best)==0);
        aliveFlag=true;best={};publishCount=0;
        auto candidate=[&](P,std::atomic<uint64_t>*,uint64_t){LyricsProviderResponse r;r.data=make(LyricsStatus::PossibleMatch);return r;};
        expect("parallel path keeps tentative lyrics unconfirmed",!RunFastLyrics(reqFast,best,false,candidate,alive,publish,transient)&&publishCount==0&&LyricQuality(best)==2);
        // Exact cache keyed by real SMTC metadata and enabled providers; no provider calls.
        MediaState m{};m.active=true;m.title=L"Synthetic Cached Song";m.artist=L"Synthetic Artist";m.album=L"Synthetic Album";m.durationSec=120;m.trackGeneration=55;m.sourceEpoch=7;
        ModSettings cfg{};cfg.lyricsOnlineAuto=true;cfg.lyricsLrclib=true;
        LyricsRequest cacheReq{};cacheReq.allowOnline=true;cacheReq.lrclib=true;
        LyricsTrackData cached=make(LyricsStatus::Synced);cached.trackKey=MakeTrackLyricsKey(m);
        {std::lock_guard<std::mutex> g(g_lyricsMutex);RememberLyrics(cached.trackKey+L"|providers:"+std::to_wstring(LyricsProviderMask(cacheReq)),cached,GetTickCount64(),false);}
        const bool posted=RequestLyricsLookupForTrack(m,cfg,false,1);
        {std::lock_guard<std::mutex> g(g_lyricsMutex);expect("cache hit ready immediately with current generation",posted&&g_lyricsPendingReq.cacheDelivered&&g_lyricsReady.trackGeneration==55&&g_lyricsReady.sourceEpoch==7);}
    }

    {
        auto owner=std::make_unique<JunkiNotchUiController>();auto& u=*owner;ModSettings cfg{};
        cfg.enableMedia=cfg.enableTimer=cfg.enableFileShelf=true;
        expect("seven active dock pages",VisiblePages(u,cfg).count==8&&VisiblePages(u,cfg).slot(5)<0);
        expect("legacy dock order preserves remaining IDs",ParseDockPrefs(u,"8 1 7 1 @pages 98 7 5 4 0 6 2 3 1")&&u.dockOrder==std::array<int,8>{7,4,0,6,2,3,1,kResourcesPage});
        expect("legacy hidden flags kept",u.hiddenPages==66&&u.widgetPair[0]==8&&u.widgetPair[1]==2);
        expect("legacy selected retired page fallback",ParseDockPrefs(u,"1 2 0 1 @pages 223 0 1 2 3 4 5 6 7")&&VisiblePages(u,cfg).count==2&&VisiblePages(u,cfg).ids[0]==2&&u.widgetPair[0]==3&&u.widgetPair[1]==2);
        expect("legacy minimal prefs migrate",ParseDockPrefs(u,"1 1 0 0")&&u.widgetPair[0]==2&&u.widgetPair[1]==3&&VisiblePages(u,cfg).count==8);
        expect("dock roundtrip preserves state",ParseDockPrefs(u,EncodeDockPrefs(u))&&u.dockOrder==kDockPages&&u.widgetPair[0]==2&&u.widgetPair[1]==3);
        const auto original=u.dockOrder;
        expect("malformed dock prefs rejected without mutation",!ParseDockPrefs(u,"0 2 0 0 @pages 0 0 1 2 3 4 4 6 7")&&u.dockOrder==original);
        bool cycles=true;int id=0;for(int i=0;i<8;i++){cycles&=WidgetIndex(id)>=0&&id!=1;id=AdvanceWidget(id,1);}cycles&=id==0&&AdvanceWidget(0,-1)==8&&AdvanceWidget(2,-1)==0;
        expect("eight widgets cycle both directions",cycles);
        expect("retired page cannot route",!PageAvailable(5,cfg)&&ActivityPage(ActivityId::Weather)==7&&ActivityPage(ActivityId::History)==6);
        u.panelPage=5;NormalizePage(u,cfg);expect("retired current page normalized",IsDockPage(u.panelPage));
    }
    {
        HWND window=CreateWindowExW(0,L"STATIC",L"Fixture",WS_POPUP,0,0,320,200,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        expect("right-click fixture window created",window!=nullptr);
        if(window){
            auto owner=std::make_unique<JunkiNotchUiController>();auto& u=*owner;u.studioSample=true;u.frameScale=1.f;
            SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(&u));
            const auto settings=g_settings;g_settings=ModSettings{};g_settings.appearanceGlass=true;
            bool stable=true;
            for(auto mode:{JunkiNotchVisualMode::Compact,JunkiNotchVisualMode::Expanded}){
                u.mode=mode;
                for(auto theme:{JunkiNotchTheme::LiquidGlass,JunkiNotchTheme::Acrylic,JunkiNotchTheme::Mica,JunkiNotchTheme::Solid}){
                    g_settings.theme=theme;u.hasQuickTheme=false;u.quickTheme=JunkiNotchTheme::LiquidGlass;
                    const auto before=ResolveEffectiveTheme(u,g_settings);
                    JunkiNotchWndProcImpl(window,WM_RBUTTONUP,0,MAKELPARAM(35,45));
                    stable&=!u.hasQuickTheme&&ResolveEffectiveTheme(u,g_settings)==before;
                }
            }
            expect("empty background right-click preserves all four themes in compact and expanded",stable);
            u.mode=JunkiNotchVisualMode::Expanded;u.hasQuickTheme=true;u.quickTheme=JunkiNotchTheme::Mica;
            JunkiNotchWndProcImpl(window,WM_RBUTTONUP,0,MAKELPARAM(35,45));
            expect("right-click preserves explicitly chosen override",u.hasQuickTheme&&u.quickTheme==JunkiNotchTheme::Mica);
            g_settings=settings;SetWindowLongPtrW(window,GWLP_USERDATA,0);DestroyWindow(window);
        }
    }
    {
        expect("music rail expands smoothly with hover and press",MusicRailHalfHeight(0,0)==2.f&&MusicRailHalfHeight(1,0)==3.f&&MusicRailHalfHeight(1,1)==5.f);
        expect("rail endpoints clamp exactly",RailFraction(-25,{10,0,110,20})==0.f&&RailFraction(200,{10,0,110,20})==1.f&&RailFraction(60,{10,0,110,20})==.5f);
        auto owner=std::make_unique<JunkiNotchUiController>();auto& u=*owner;u.mode=JunkiNotchVisualMode::Expanded;u.expandedActivity=ActivityId::Media;u.studioSample=true;ModSettings cfg{};
        auto oldMedia=g_mediaState;auto oldHw=g_hwState;auto oldCmd=g_pendingMediaCmd;auto oldEvent=g_mediaCmdEvent;auto oldHwEvent=g_hwCmdEvent;auto oldVolume=g_pendingSetVolume.load();
        g_mediaCmdEvent=CreateEventW(nullptr,FALSE,FALSE,nullptr);g_hwCmdEvent=CreateEventW(nullptr,FALSE,FALSE,nullptr);
        g_mediaState=MediaState{};g_mediaState.active=g_mediaState.canSeek=g_mediaState.hasTimeline=true;g_mediaState.durationSec=200;g_mediaState.trackGeneration=42;g_mediaState.startSec=5;u.shownTrack=u.dragTrack=42;g_pendingMediaCmd=MediaCommandType::None;
        u.activeDragId=HitId::MediaSeekBar;CaptureMusicRail(u,{HitId::MediaSeekBar,0,{10,0,110,20},true},cfg);
        u.hits={{HitId::MediaSeekBar,0,{200,0,400,20},true}};
        ApplySliderDrag(u,HitId::MediaSeekBar,60);
        expect("seek preview uses frozen visible bounds without command",u.previewPosition==100&&g_pendingMediaCmd==MediaCommandType::None&&WaitForSingleObject(g_mediaCmdEvent,0)==WAIT_TIMEOUT);
        ApplySliderDrag(u,HitId::MediaSeekBar,85,0,true);
        expect("seek release commits one final position",g_pendingMediaCmd==MediaCommandType::SeekSeconds&&g_pendingSeekSec==155&&WaitForSingleObject(g_mediaCmdEvent,0)==WAIT_OBJECT_0);
        g_pendingMediaCmd=MediaCommandType::None;g_mediaState.trackGeneration=43;
        ApplySliderDrag(u,HitId::MediaSeekBar,110,0,true);
        expect("track switch rejects stale seek release",g_pendingMediaCmd==MediaCommandType::None);
        u.cancelMusicDrag();expect("cancel clears captured rail and stale preview",u.musicDragHit.id==HitId::None&&u.previewUntil==0);
        u.activeDragId=HitId::VolumeSlider;g_hwState.volume=.5f;
        CaptureMusicRail(u,{HitId::VolumeSlider,0,{50,0,90,20},true},cfg);
        u.hits={{HitId::VolumeSlider,0,{10,0,90,20},true}};
        ApplySliderDrag(u,HitId::VolumeSlider,60);
        expect("volume tracks actual visible width, not hidden area",std::abs(g_pendingSetVolume.load()-.25f)<.001f&&std::abs(g_hwState.volume-.25f)<.001f);
        ApplySliderDrag(u,HitId::VolumeSlider,120,0,true);
        expect("volume drag outside the rail clamps to endpoint",g_pendingSetVolume.load()==1.f);
        u.cancelMusicDrag();u.activeDragId=HitId::None;
        g_mediaState=oldMedia;g_hwState=oldHw;g_pendingMediaCmd=oldCmd;g_pendingSetVolume.store(oldVolume);CloseHandle(g_mediaCmdEvent);CloseHandle(g_hwCmdEvent);g_mediaCmdEvent=oldEvent;g_hwCmdEvent=oldHwEvent;
        JunkiNotchUiController::MusicRail rail;rail.step(true,false,1000,true);rail.step(true,false,1120,true);const auto mid=rail.value;rail.step(false,false,1120,true);
        expect("volume reveal reversal preserves current pose",mid>0.f&&mid<1.f&&rail.value==mid);
        rail.step(false,false,2100,true);expect("volume retract finishes at zero after grace",rail.value==0.f);
    }
    {
        auto u=std::make_unique<JunkiNotchUiController>();ModSettings cfg{};cfg.reducedMotionMode=ReducedMotionMode::Off;cfg.sizingMode=SizingMode::Auto;
        MediaState m{};m.active=true;m.hasTimeline=true;m.durationSec=180;u->mode=JunkiNotchVisualMode::Expanded;u->expandedActivity=ActivityId::Media;u->panelPage=0;u->dpiScale=1;u->monRect={0,0,1920,1080};
        const auto range=InlineLyricsWidths(*u,cfg,m);
        expect("inline width endpoints use actual adaptive geometry",range.closed==396.f&&range.open==560.f&&InlineLyricsWidthCoupled(range));
        bool continuous=true,aligned=true,noOvershoot=true,settled=true;float worst=0;
        for(int hz:{60,120,144}){
            u->mediaInlineLyrics=false;u->mediaPaneReveal.Snap(0);u->inlineLyricsToggleAt=0;u->inlineLyricsPoseBias=0;
            float w,h,r,a;ComputeTargetGeometry(*u,cfg,m,w,h,r,a);u->spW.Snap(w);u->spH.Snap(h);u->spBotR.Snap(r);u->spAlpha.Snap(a);
            for(int frame=0;frame<hz*4;frame++){
                const bool toggle=frame<hz*3&&frame%std::max(1,hz/14)==0;
                if(toggle){const auto oldW=u->spW,oldH=u->spH,oldMix=u->mediaPaneReveal;BeginInlineLyricsSwitch(*u,cfg,m,1000+1000ull*frame/hz);u->mediaInlineLyrics=!u->mediaInlineLyrics;
                    continuous&=oldW.x==u->spW.x&&oldW.v==u->spW.v&&oldH.x==u->spH.x&&oldH.v==u->spH.v&&oldMix.x==u->mediaPaneReveal.x;}
                ComputeTargetGeometry(*u,cfg,m,w,h,r,a);u->spW.t=w;u->spH.t=h;u->spBotR.t=r;u->spAlpha.t=a;u->mediaPaneReveal.t=u->mediaInlineLyrics?1.f:0.f;
                const float prior=u->spW.x;AdvanceJunkiNotchShape(*u,cfg,1.f/hz,true,true);AdvanceInlineLyricsPose(*u,cfg,m,1.f/hz,false);
                worst=std::max(worst,std::abs(u->spW.x-prior));
                aligned&=std::abs(u->mediaPaneReveal.x-InlineLyricsWidthMix(u->spW.x,range))<.005f;
                noOvershoot&=u->spW.x>=range.closed-.6f&&u->spW.x<=range.open+.6f&&std::isfinite(u->spH.x);
            }
            settled&=std::abs(u->spW.x-u->spW.t)<.2f&&std::abs(u->mediaPaneReveal.x-u->mediaPaneReveal.t)<.002f;
        }
        expect("rapid toggles preserve width height and pane pose at input",continuous);
        expect("pane and actual width aligned at 60 120 144 Hz",aligned);
        expect("rapid reversal bounds and no large frame jump",noOvershoot&&worst<24.f);
        expect("final target settles after spam",settled);
        u->inlineLyricsToggleAt=1000;expect("transient leave guarded but intentional leave expires",u->HoldInlineLyricsLeave(1100)&&!u->HoldInlineLyricsLeave(1450));
        u->panelPage=2;expect("other pages do not inherit lyrics leave guard",!u->HoldInlineLyricsLeave(1100));u->panelPage=0;
        cfg.sizingMode=SizingMode::Fixed;cfg.expandedWidth=560;u->hasQuickSizing=false;u->mediaInlineLyrics=true;u->mediaPaneReveal.Snap(0.f);
        const auto same=InlineLyricsWidths(*u,cfg,m);AdvanceInlineLyricsPose(*u,cfg,m,.016f,false);
        expect("same-width fixed layout uses finite fallback motion",!InlineLyricsWidthCoupled(same)&&u->mediaPaneReveal.x>0.f&&u->mediaPaneReveal.x<1.f);
        AdvanceInlineLyricsPose(*u,cfg,m,.016f,true);expect("reduced motion snaps once to the desired pane",u->mediaPaneReveal.x==1.f&&u->mediaPaneReveal.v==0.f);
        cfg.sizingMode=SizingMode::Auto;u->spW.Snap(440.f);u->mediaPaneReveal.Snap(.8f);BeginInlineLyricsSwitch(*u,cfg,m,2000);u->mediaInlineLyrics=false;
        const float prev=u->mediaPaneReveal.x;AdvanceInlineLyricsPose(*u,cfg,m,.001f,false);expect("early click rebases existing visual phase",std::abs(u->mediaPaneReveal.x-prev)<.02f);
    }
    {
        MediaSessionSummary playing{};playing.identity=1;playing.aumid=L"player";playing.title=L"Track";playing.artist=L"Artist";playing.playing=true;
        MediaSessionSummary empty{};empty.identity=2;empty.aumid=L"idle";empty.paused=true;
        MediaSessionSummary paused{};paused.identity=3;paused.aumid=L"other";paused.title=L"Loaded track";paused.paused=true;
        MediaSessionSummary stopped=playing;stopped.identity=4;stopped.playing=false;
        MediaSessionSummary spaces=empty;spaces.identity=5;spaces.title=L"  \t ";
        expect("paused registration with no track is not selectable",!MusicSourceSelectable(empty));
        expect("whitespace and stopped registrations are not selectable",!MusicSourceSelectable(spaces)&&!MusicSourceSelectable(stopped));
        expect("playing and loaded paused sessions are selectable",MusicSourceSelectable(playing)&&MusicSourceSelectable(paused));
        MediaState m{};m.active=true;m.identity=1;m.sessions={playing,empty,stopped};
        expect("one real source: nothing to cycle to",NextMusicSource(m)==0);
        m.sessions.push_back(paused);
        expect("cycle skips empty and stopped sources",NextMusicSource(m)==3);
        m.identity=3;expect("cycle wraps back to playing source",NextMusicSource(m)==1);
        m.identity=999;expect("missing selected identity returns to playing source",NextMusicSource(m)==1);
        m.sessions={empty,stopped,spaces};expect("no usable sources means no next action",NextMusicSource(m)==0);
        expect("manual selection must exist in verified choices",!ContainsMusicSource(m.sessions,2)&&!ContainsMusicSource(m.sessions,999));
        m.sessions={playing,paused};expect("live playing session is accepted",ContainsMusicSource(m.sessions,1));
        auto replacement=playing;replacement.identity=7;
        expect("recover unique replacement by exact app and metadata",RecoverMusicSource({replacement,empty},playing.aumid,playing.title,playing.artist,playing.album)==7);
        expect("refuse ambiguous wrapper replacement",RecoverMusicSource({replacement,playing},playing.aumid,playing.title,playing.artist,playing.album)==0);
        expect("same-size session changes trigger render comparison",std::vector<MediaSessionSummary>{playing}!=std::vector<MediaSessionSummary>{paused});
        // Invoke the actual click handler; no command for a single valid source.
        auto u=std::make_unique<JunkiNotchUiController>();u->shownSource=1;u->shownTrack=55;
        auto before=g_mediaState;auto event=g_mediaCmdEvent;auto prevCmd=g_pendingMediaCmd;auto prevRequested=g_requestedSession;auto prevEpoch=g_selectionEpoch.load();
        g_mediaCmdEvent=CreateEventW(nullptr,FALSE,FALSE,nullptr);g_pendingMediaCmd=MediaCommandType::None;
        g_mediaState=m;g_mediaState.active=true;g_mediaState.identity=1;g_mediaState.trackGeneration=55;g_mediaState.sessions={playing,empty};
        HandleClickAction(*u,{HitId::MediaSessionCycle,0,{},true},0);
        expect("stale next-source click with only one valid player sends no command",g_pendingMediaCmd==MediaCommandType::None&&WaitForSingleObject(g_mediaCmdEvent,0)==WAIT_TIMEOUT);
        g_mediaState.sessions.push_back(paused);
        HandleClickAction(*u,{HitId::MediaSessionCycle,0,{},true},0);
        expect("next-source click selects verified loaded player",g_pendingMediaCmd==MediaCommandType::SelectSession&&g_requestedSession==3&&WaitForSingleObject(g_mediaCmdEvent,0)==WAIT_OBJECT_0);
        CloseHandle(g_mediaCmdEvent);g_mediaCmdEvent=event;g_mediaState=before;g_pendingMediaCmd=prevCmd;g_requestedSession=prevRequested;g_selectionEpoch.store(prevEpoch);
    }
    {
        MusicSourceMotion f;
        expect("first playback does not flip",!f.observe(1,11,1000,true,false)&&f.progress(.8f,1000,false)==.8f);
        expect("same source song change stays immediate",!f.observe(1,12,1010,true,false)&&f.progress(.75f,1010,false)==.75f);
        expect("next source begins at old cover width and prior fill",f.observe(2,13,1020,true,false)&&f.width(1020)==1.f&&f.progress(.1f,1020,false)==.75f);
        const float a=f.width(1120),b=f.width(1220),c=f.width(1320);
        expect("cover turns edge-on before displaying new face",a>b&&b>c&&c<.03f&&f.outgoing(1319)&&!f.outgoing(1320));
        expect("new sleeve unfolds smoothly",f.width(1420)>c&&f.width(1620)>f.width(1420)&&f.width(1840)==1.f);
        const float mid=f.progress(.1f,1520,false);
        expect("source progress animates without overshoot",mid>.1f&&mid<.75f&&f.progress(.1f,2020,false)==.1f);
        f.tick(2020);expect("source transition releases animation at endpoint",!f.began&&!f.smoothProgress);
        f.observe(3,14,2100,true,false);const auto width=f.width(2230);
        f.observe(4,15,2230,true,false);expect("rapid next source preserves visual width",std::abs(f.width(2230)-width)<.0001f);
        expect("manual seek interrupts only progress easing",f.progress(.6f,2240,true)==.6f&&f.flipping(2240));
        expect("reduced motion immediately restores width",!f.observe(5,16,2300,true,true)&&f.width(2300)==1.f&&f.progress(.2f,2300,true)==.2f);
        f.observe(6,17,2400,true,false);f.observe(6,17,2500,false,false);
        expect("closing player cancels source animation",!f.began&&f.source==0);
        MusicCaption cap;cap.set(1,L"First",L"Artist",L"Player A",1000,false);
        cap.set(1,L"Second",L"Artist",L"Player A",1100,false);expect("ordinary track caption duration unchanged",cap.duration()==MusicCaption::slide);
        cap.set(2,L"Other",L"Artist 2",L"Player B",1200,false);
        expect("source caption has longer separate transition",cap.sourceSwap&&cap.duration()==MusicCaption::sourceSlide&&cap.sourceAlpha(1300,false)==1.f);
        expect("source label holds then fades to artist",cap.sourceAlpha(1200+MusicCaption::hold+130,false)>0.f&&cap.sourceAlpha(1200+MusicCaption::hold+MusicCaption::fade,false)==0.f);
    }
    {
        auto render=std::make_unique<JunkiNotchUiController>();
        HDC dc=CreateCompatibleDC(nullptr);void* bits=nullptr;BITMAPINFO bmi{};
        bmi.bmiHeader={sizeof(BITMAPINFOHEADER),128,-96,1,32,BI_RGB,0,0,0,0,0};
        HBITMAP dib=CreateDIBSection(dc,&bmi,DIB_RGB_COLORS,&bits,nullptr,0);
        HGDIOBJ old=dc&&dib?SelectObject(dc,dib):nullptr;
        bool ok=dc&&dib&&bits&&old&&old!=HGDI_ERROR;
        if(ok)ok=SUCCEEDED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,render->d2dFactory.Put()));
        const auto props=D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED),96,96);
        if(ok)ok=SUCCEEDED(render->d2dFactory->CreateDCRenderTarget(&props,render->gdiRt.Put()));
        RECT bounds{0,0,128,96};if(ok)ok=SUCCEEDED(render->gdiRt->BindDC(dc,&bounds));
        if(ok)ok=SUCCEEDED(render->gdiRt->QueryInterface(__uuidof(ID2D1RenderTarget),render->rt.PutVoid()));
        ComPtr<ID2D1SolidColorBrush> surface,glyph;ComPtr<ID2D1Bitmap> red,blue;
        if(ok){
            std::array<uint32_t,32*32> r{},b{};r.fill(0xffff0000u);b.fill(0xff0000ffu);
            // Distinct bright edges prove transforming the whole image, not cropping
            // the sides out as its visible width shrinks.
            for(int y=0;y<32;y++){r[y*32]=r[y*32+1]=0xff00ff00u;b[y*32]=b[y*32+1]=0xff00ff00u;}
            const auto bp=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
            ok=SUCCEEDED(render->rt->CreateBitmap({32,32},r.data(),128,bp,red.Put()))&&
               SUCCEEDED(render->rt->CreateBitmap({32,32},b.data(),128,bp,blue.Put()))&&
               SUCCEEDED(render->rt->CreateSolidColorBrush(D2D1::ColorF(.25f,.25f,.25f),surface.Put()))&&
               SUCCEEDED(render->rt->CreateSolidColorBrush(D2D1::ColorF(1,1,1,1),glyph.Put()));
        }
        if(ok){
            auto bp=D2D1::BitmapBrushProperties(D2D1_EXTEND_MODE_CLAMP,D2D1_EXTEND_MODE_CLAMP);
            ok=SUCCEEDED(render->rt->CreateBitmapBrush(red.Get(),bp,render->sourceFlipOldBrush.Put()));
            render->artBitmap=blue;render->sourceMotion.observe(1,11,990,true,false);render->sourceMotion.observe(2,12,1000,true,false);
        }
        struct Sample{int width=0,left=128,right=-1;uint32_t center=0;};
        auto frame=[&](ULONGLONG now){
            Sample sample;
            render->rt->BeginDraw();render->rt->Clear(D2D1::ColorF(0,0,0,1));
            DrawMusicSourceFlip(*render,{32,16,96,80},10.f,surface.Get(),glyph.Get(),now);
            ok&=SUCCEEDED(render->rt->EndDraw());GdiFlush();
            const auto* pixels=static_cast<const uint32_t*>(bits);
            sample.center=pixels[48*128+63];
            for(int x=0;x<128;x++)if(((pixels[48*128+x]&0xffu)>8u||((pixels[48*128+x]>>8)&0xffu)>8u||((pixels[48*128+x]>>16)&0xffu)>8u)){++sample.width;sample.left=std::min(sample.left,x);sample.right=std::max(sample.right,x);}
            return sample;
        };
        if(ok){
            const auto start=frame(1000),turning=frame(1200),edge=frame(1300),opening=frame(1500),end=frame(1820);
            expect("rendered old sleeve compresses to edge, then new sleeve opens",
                ok&&start.width>=62&&turning.width>edge.width&&edge.width<=6&&opening.width>edge.width&&end.width>=62);
            expect("rendered flip keeps artwork center and displays correct face",
                (start.center&0x00ff0000u)>0x00800000u&&(end.center&0xffu)>0x80u&&
                std::abs(start.left+start.right-127)<=2&&std::abs(turning.left+turning.right-127)<=2&&
                std::abs(opening.left+opening.right-127)<=2);
            render->artBrush.Reset();render->artBitmap.Reset();
            const auto fallback=frame(1820);
            expect("missing destination artwork uses fallback without blank panel",ok&&fallback.width>=62);
        }else expect("create actual source flip render surface",false);
        render->sourceFlipOldBrush.Reset();render->artBrush.Reset();render->artBitmap.Reset();render->rt.Reset();render->gdiRt.Reset();
        if(old&&old!=HGDI_ERROR)SelectObject(dc,old);
        if(dib)DeleteObject(dib);if(dc)DeleteDC(dc);
    }
    {
        auto u=std::make_unique<JunkiNotchUiController>();
        auto& rail=u->musicVolumeRail;
        rail.step(true,false,1000,true);
        rail.step(true,false,1080,true);const auto first=rail.value;
        rail.step(true,false,1280,true);const auto middle=rail.value;
        rail.step(true,false,1565,true);
        expect("volume reveal delays then expands steadily",first>0.f&&first<middle&&middle<1.f&&rail.value==1.f);
        rail.step(false,false,1600,true);rail.step(false,false,2000,true);
        expect("leaving speaker retains full width through hover grace",rail.value==1.f);
        rail.step(false,false,2200,true);const auto close=rail.value;
        rail.step(true,false,2200,true);
        expect("reentering volume rail does not jump",close>0.f&&close<1.f&&close==rail.value);
        rail.step(true,true,2201,true);expect("reduced motion opens immediately",rail.value==1.f);
        auto& v=u->musicVolumeVisual;
        v.step(.8f,.016f,true);expect("initial volume accurately painted",v.shown(0)==.8f);
        v.step(.2f,.016f,false);expect("volume fill follows a changed level smoothly",v.level>.2f&&v.level<.8f);
        bool mono=true;float last=v.level;
        for(int i=0;i<40;++i){v.step(.2f,.016f,false);mono&=v.level<=last&&v.level>=.2f;last=v.level;}
        expect("volume fill converges without overshoot",mono&&v.level==.2f);
        v.step(.9f,.016f,true);expect("reduced motion snaps displayed volume",v.level==.9f);
        using Visual=JunkiNotchUiController::MusicVolumeVisual;
        expect("zero volume has no waves",Visual::wave(0,false)==0&&Visual::wave(0,true)==0);
        expect("low volume has one wave and high volume has two",Visual::wave(.25f,false)==1&&Visual::wave(.25f,true)==0&&Visual::wave(.8f,true)==1);
        const auto event=g_hwCmdEvent;const auto oldHw=g_hwState;const int oldMute=g_pendingToggleMute.load();
        g_hwCmdEvent=CreateEventW(nullptr,FALSE,FALSE,nullptr);g_hwState.audioReady=true;g_pendingToggleMute.store(0);
        HandleClickAction(*u,{HitId::MediaVolumeReveal,0,{},true},0);
        expect("speaker click sends system mute toggle",g_pendingToggleMute.load()==1&&WaitForSingleObject(g_hwCmdEvent,0)==WAIT_OBJECT_0);
        HandleClickAction(*u,{HitId::MediaVolumeReveal,0,{},true},0);
        expect("rapid double click queues even mute parity",g_pendingToggleMute.load()==0);
        g_hwState.audioReady=false;HandleClickAction(*u,{HitId::MediaVolumeReveal,0,{},true},0);
        expect("unavailable audio disables mute action",g_pendingToggleMute.load()==0);
        g_hwState=oldHw;g_pendingToggleMute.store(oldMute);CloseHandle(g_hwCmdEvent);g_hwCmdEvent=event;
    }
    {
        MusicSeekVisual f;
        expect("regular playback paints directly",f.step(10,.2f,1000,false,false)==.2f&&f.step(10,.205f,1016,false,false)==.205f);
        expect("click changes target without jumping the initial fill",f.step(10,.8f,1032,true,false)==.205f&&f.moving);
        const auto a=f.step(10,.8f,1048,true,false);
        expect("seek fill catches up progressively",a>.205f&&a<.8f);
        bool monotonic=true;float last=a;
        for(int i=1;i<=80;i++){float v=f.step(10,.8f,1048+16*i,false,false);monotonic&=v>=last&&v<=.8f;last=v;}
        expect("released seek continues then settles exactly",monotonic&&last==.8f&&!f.moving);
        f.step(10,.15f,2400,true,false);f.step(10,.15f,2432,true,false);
        const float back=f.value;
        const auto reverse=f.step(10,.95f,2448,true,false);
        expect("drag reversal retargets smoothly without overshoot",reverse>back&&reverse<.95f);
        expect("new song cannot inherit the prior seek fill",f.step(11,.05f,2450,false,false)==.05f&&!f.moving);
        f.step(11,.7f,2466,true,false);
        expect("reduced or source motion uses the exact supplied fill",f.step(11,.9f,2480,true,true)==.9f&&!f.moving);
        expect("compact music seek rail holds six DIP while pressed",
            MusicRailHalfHeight(0,0,2,true)==2.f&&MusicRailHalfHeight(1,0,2,true)==3.f&&
            MusicRailHalfHeight(1,1,2,true)==3.f&&MusicRailHalfHeight(0,1,2,true)==3.f);
    }
    {
        auto u=std::make_unique<JunkiNotchUiController>();
        ModSettings cfg{};cfg.resolvedLang=UiLang::En;
        u->mode=JunkiNotchVisualMode::Expanded;u->expandedActivity=ActivityId::Media;u->panelPage=0;u->mediaInlineLyrics=true;
        u->lyricsData.status=LyricsStatus::Unsynced;
        u->lyricsData.plainLines={L"One",L"Two",L"Three",L"Four",L"Five",L"Six",L"Seven",L"Eight"};
        u->plainLyricVisible=3;u->plainLyricScroll=0;
        expect("inline plain lyrics scroll beyond the first lines",ConsumeMediaLyricsWheel(*u,HitId::LyricWheelBody,-WHEEL_DELTA)&&u->plainLyricScroll==1);
        u->lyricsData.status=LyricsStatus::Synced;
        expect("wheel over a clickable synced line belongs to lyrics",ConsumeMediaLyricsWheel(*u,HitId::MediaLyricSeek,-WHEEL_DELTA));
        expect("wheel outside inline lyrics still navigates pages",!ConsumeMediaLyricsWheel(*u,HitId::PanelPage,-WHEEL_DELTA));
        bool noTips=true;
        for(auto id:{HitId::MediaPrev,HitId::MediaNext,HitId::MediaPlayPause,HitId::MediaSessionCycle,HitId::MediaSessionPicker,HitId::MediaVolumeReveal,HitId::MediaInlineLyrics,HitId::MediaLyricSeek})
            noTips&=ResolveTooltipText(*u,cfg,{id,0,{},true}).empty();
        expect("obvious music controls have no redundant hover tooltip",noTips);
        expect("warning for uncertain lyrics is retained",!ResolveTooltipText(*u,cfg,{HitId::LyricsAcceptPossible,0,{},true}).empty());
        expect("keyboard label remains available",!ResolveTooltipText(*u,cfg,{HitId::MediaVolumeReveal,0,{},true},false).empty());
        expect("page arrows do not pop up redundant labels",!ShouldShowHoverTooltip({HitId::PanelPage,9,{},true})&&!ShouldShowHoverTooltip({HitId::PanelPage,11,{},true}));
        u->lyricsData.status=LyricsStatus::Unsynced;u->plainLyricScroll=0;
        for(int i=0;i<20;i++)ConsumeMediaLyricsWheel(*u,HitId::LyricWheelBody,-WHEEL_DELTA);
        expect("inline plain lyrics can reach their very last line",u->plainLyricScroll==7);
        ConsumeMediaLyricsWheel(*u,HitId::LyricWheelBody,WHEEL_DELTA);
        expect("inline plain scrolling is reversible",u->plainLyricScroll==6);
        u->mediaShowLyrics=true;u->plainLyricVisible=3;u->plainLyricScroll=4;
        ConsumeMediaLyricsWheel(*u,HitId::LyricWheelBody,-WHEEL_DELTA);ConsumeMediaLyricsWheel(*u,HitId::LyricWheelBody,-WHEEL_DELTA);
        expect("full lyric viewport retains its old end clamp",u->plainLyricScroll==5);
        InlineLyricMotion motion;
        motion.retarget(8,false,1000);motion.retarget(9,true,1100);
        expect("normal next lyric starts at previous row",motion.offset(1100)==-1.f);
        const float left=9.f+motion.offset(1180);
        motion.retarget(10,true,1180);
        expect("rapid next lyric preserves the visible row pose",std::abs(10.f+motion.offset(1180)-left)<.001f);
        const float forward=10.f+motion.offset(1250);
        motion.retarget(9,true,1250);
        expect("backwards lyric retarget is continuous",std::abs(9.f+motion.offset(1250)-forward)<.001f);
        expect("lyric scroll finishes at the current line",motion.offset(1600)==0.f);
        motion.retarget(18,true,1640);expect("large seek snaps to correct lyric",motion.offset(1640)==0.f&&motion.index==18);
        motion.retarget(19,false,1700);expect("reduced motion or hidden lane stays exact",motion.offset(1700)==0.f&&motion.index==19);

    }
    {
        using Motion=JunkiNotchUiController::MusicControlMotion;
        Motion m;
        m.step(HitId::MediaNext,HitId::None,true,false,.016f);
        expect("icon hover grows from rest without instant jump",m.scale(HitId::MediaNext,true)>1.f&&m.scale(HitId::MediaNext,true)<1.12f);
        for(int i=0;i<40;++i)m.step(HitId::MediaNext,HitId::None,true,false,.016f);
        expect("icon settles at measured hover enlargement",m.scale(HitId::MediaNext,true)==1.12f&&!m.moving);
        m.step(HitId::MediaPrev,HitId::None,true,false,.016f);
        expect("switching hover grows new glyph while old one relaxes",m.scale(HitId::MediaPrev,true)>1.f&&m.scale(HitId::MediaNext,true)>1.f&&m.scale(HitId::MediaNext,true)<1.12f);
        for(int i=0;i<40;++i)m.step(HitId::MediaPrev,HitId::MediaPrev,true,false,.016f);
        expect("pressed glyph compresses with fixed neighbors",m.scale(HitId::MediaPrev,true)==.90f&&m.scale(HitId::MediaNext,true)==1.f);
        expect("disabled icon never scales",m.scale(HitId::MediaPrev,false)==1.f);
        m.step(HitId::MediaInlineLyrics,HitId::None,true,true,.016f);
        expect("reduced motion snaps without ongoing animation",m.scale(HitId::MediaInlineLyrics,true)==1.12f&&!m.moving);
        m.step(HitId::MediaInlineLyrics,HitId::None,false,false,.016f);
        expect("hidden player resets icon motion",m.scale(HitId::MediaInlineLyrics,true)==1.f&&!m.moving);
        HitRegion next{HitId::MediaNext,0,{},true};
        expect("transport releases only on current enabled original button",Motion::releaseMatches(HitId::MediaNext,0,42,next,42)&&
            !Motion::releaseMatches(HitId::MediaPrev,0,42,next,42)&&!Motion::releaseMatches(HitId::MediaNext,0,42,next,43)&&
            !Motion::releaseMatches(HitId::MediaNext,0,42,{},42));
        next.enabled=false;
        expect("disabled transport release is canceled",!Motion::releaseMatches(HitId::MediaNext,0,42,next,42));
    }
    if(argc==2&&std::string(argv[1])=="--sessions"){
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
        auto stop=CreateEventW(nullptr,TRUE,FALSE,nullptr);
        auto op=wmc::GlobalSystemMediaTransportControlsSessionManager::RequestAsync();
        if(!WaitWinRtAsync(op,1500,stop)){CloseHandle(stop);return 2;}
        auto mgr=op.GetResults();std::vector<SessionEntry> known;uint64_t serial=0;
        std::vector<MediaSessionSummary> valid;
        const auto recommended=RecommendSession(mgr,known,serial,valid,stop);
        MediaState m;m.sessions=valid;
        for(const auto& e:known)if(e.object==recommended)m.identity=e.identity;
        std::printf("LIVE registered=%zu selectable=%zu recommended=%llu alternate=%llu\n",known.size(),valid.size(),static_cast<unsigned long long>(m.identity),static_cast<unsigned long long>(NextMusicSource(m)));
        for(const auto& e:known){const auto app=FriendlyAppName(e.object.SourceAppUserModelId().c_str());std::printf("  %s eligible=%d\n",WideToUtf8(app).c_str(),ContainsMusicSource(valid,e.identity));}
        expect("published live choices all have verified media",std::all_of(valid.begin(),valid.end(),MusicSourceSelectable));
        expect("live recommendation is a verified choice or absent",!m.identity||ContainsMusicSource(valid,m.identity));
        CloseHandle(stop);winrt::uninit_apartment();
    }
    if(argc==2&&std::string(argv[1])=="--live"){
    req.title=L"E85";req.artist=L"Don Toliver";req.album=L"OCTANE";req.durationSec=153;
    bool red=TryAdditionalLyrics(req,true,data,nullptr,0);std::printf("LIVE lrc.red %s (lines=%zu, no contents logged)\n",red?"PASS":"UNVERIFIED",red?data.lines.size():0);
    req.title=L"Bohemian Rhapsody";req.artist=L"Queen";req.album=L"A Night at the Opera";req.durationSec=355;
    bool mega=TryAdditionalLyrics(req,false,data,nullptr,0);std::printf("LIVE Megalobiz %s (lines=%zu, no contents logged)\n",mega?"PASS":"UNVERIFIED",mega?data.lines.size():0);
    LyricsRequest unison{};unison.trackKey=L"unison-live";unison.title=L"Explorer";unison.artist=L"Justice, Connan Mockasin";unison.album=L"Hyperdrama";unison.durationSec=249;unison.allowOnline=true;unison.unison=true;
    bool transient=false;LyricsTrackData uni;
    const bool unisonOk=TryUnisonLyrics(unison,uni,nullptr,0,transient);
    std::printf("LIVE Unison %s (lines=%zu, credit=%s)\n",unisonOk?"PASS":"UNVERIFIED",unisonOk?uni.lines.size():0,unisonOk&&!uni.sourceCreditUrl.empty()?"yes":"no");
    failures+=!red;failures+=!mega;failures+=!unisonOk;
    }
    CoUninitialize();
    return failures?1:0;
}
