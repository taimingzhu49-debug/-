    Logbook book;
    bool chart=false,review=false,scanned=false,saveError=false;
    int record=0;
    float sweep=0,planetYaw=0;
    void openBook(int index){
        if(review){w=World{};view=View{};ui=true;remote=false;}
        chart=true;title=true;review=false;menu=0;pause=false;
        record=std::clamp(index,0,4);trace=Trace{};resetAsk=0;
    }
    V satellite(int i)const{
        float a=.94f+1.2566f*i+.028f*sinf(elapsed*.28f);
        float dx=344.16f*cosf(a),dy=87.235f*sinf(a);
        return {845+.940f*dx-.342f*dy,330-.342f*dx-.940f*dy,0};
    }
    int whichSatellite(float x,float y)const{
        for(int i=0;i<5;i++){
            V d=satellite(i);
            if(hypotf(d.x-x,d.y-y)<25||(fabsf(d.x-x)<18&&fabsf(d.y-y-30)<15))return i;
        }
        return -1;
    }
    void page(int amount){record=(record+amount+5)%5;}
    bool playRecord(){
        World copy;
        if(!book.has(record)||!book.records[record].reconstruct(record,copy))return false;
        if(record>=3)observatory();else chapter(record+1);
        w=copy;w.dawn=0;title=chart=pause=false;review=demo=true;
        view.top=false;view.inspect=3;
        if(record>=3){view.inspect=0;view.top=true;}
        fade=.26f;return true;
    }
    void resumeBonus(){
        observatory();
        if(book.pending){
            auto& l=w.lens;l=book.lens;l.hold=l.echo=0;l.drop=l.open?1.f:0.f;
            scanned=book.scanned;w.tick(0);
            say(l.found?"已恢复回信与镜位":l.open?"已恢复远靶与镜位":"已恢复近靶与镜位");
        }
    }
    void recordState(){
        if(!review&&!title&&(w.room==4||(!demo&&w.won)))book.take(w,scanned);
    }
    void ping(){
        if(w.room!=4||w.won||trace.open()||pause||sweep>0)return;
        if(!w.lens.open){say("近靶屏蔽了回波，先完成第一次聚焦");return;}
        if(w.lens.found){say("北冕站的回信已经收到，继续点亮蓝环");return;}
        sweep=2.6f;stamp=0;ui=true;
    }
