// First-person navigation. All dimensions are in the same logical units as the HUD.
            auto cue=g.cue();
            if(!a.won&&!g.debug&&!g.remote&&g.stamp<=0&&g.feedMode!=2){
                // These indicate the current mechanical state, including lost power.
                const char* labels[3][3]={{"供能","锁桥","双环"},{"除霜","锁阀","送水"},{"引导","接力","汇聚"}};
                int phase=g.phase();
                int at=(phase<=1?0:phase==2?1:2);
                for(int i=0;i<3;i++){
                    float x=36.f+i*83;
                    C c=i==at?gold:i<at?ice:dim;
                    box(x,96,79,30,C(3,12,22,195));
                    box(x+7,107,8,8,i<=at?c:C(77,97,113));
                    label(labels[room-1][i],x+24,104,14,c,i==at);
                }
            }
            auto panel=g.feedRect(w,h);
            bool inset=g.monitoring()&&feedReady;
            bool big=inset&&g.feedMode==2;
            if(g.walking()&&!g.debug&&!a.won&&!big){
                Camera cam=g.camera();V d=cue.p-cam.eye;
                V v=cam.project(cue.p,w,h);
                bool left=dot(d,cam.r)<0;
                bool side=v.z<=0||v.x<91||v.x>w-91;
                float x=side?(left?108.f:w-108):v.x;
                float y=side?h*.435f:std::clamp(v.y,169.f,h-132);
                bool covered=inset&&x>panel.left-90&&y>panel.top-45;
                if(covered){y=panel.top-35;}
                bool out=side||covered||v.y<169||v.y>h-132;
                float base=y-63;
                if(out)base=y-15;
                std::string arrow=side?(left?"←  ":"→  "):out?(v.y<169?"↑  ":"↓  "):"";
                float wide=out?176.f:148.f;
                box(x-wide/2,base,wide,30,ink);
                label(arrow+cue.name+fmt("   %.1f m",len(d)),x,base+8,15,gold,true,.5f);
                if(!out){
                    box(x,base+30,1,18,gold);
                    sf::RectangleShape mark({9*s,9*s});
                    mark.setOrigin(4.5f*s,4.5f*s);mark.setRotation(45);
                    mark.setPosition(x*s,(y-9)*s);
                    mark.setFillColor(ink);mark.setOutlineColor(gold);mark.setOutlineThickness(1.6f*s);
                    dst.draw(mark);
                }
            }
            if(inset){
                float px=panel.left,py=panel.top,pw=panel.width,ph=panel.height-34;
                if(g.zoomFeed>0)box(0,0,w,h,C(2,10,20,sf::Uint8(148*g.zoomFeed)));
                box(px-2,py-2,pw+4,ph+38,C(6,17,27,245));
                sf::Sprite screen(feed.getTexture());screen.setPosition(px*s,(py+34)*s);
                screen.setScale(s*pw/feed.getSize().x,s*ph/feed.getSize().y);dst.draw(screen);
                box(px+12,py+13,7,7,ice);
                label(g.watchLabel(),px+30,py+9,15,white,true);
                label(big?"G   收起":"G   放大",px+pw-13,py+10,14,ice,true,1);
                box(px,py+33,pw,1,C(74,158,180));
                auto tagPort=[&](V point,const char* name,C col){
                    V p=g.watch().project(point,pw,ph);
                    if(p.z<=0||p.x<30||p.x>pw-30||p.y<26||p.y>ph-8)return;
                    float x=px+p.x,y=py+34+p.y;
                    float offset=a.room==1?(point.y>3?-1.f:1.f):1.f;
                    float dy=big?52.f:28.f;
                    float cy=std::clamp(y+offset*dy,py+46,py+ph-3);
                    box(x-24,cy-10,48,20,ink);
                    label(name,x,cy-7,13,col,true,.5f);
                };
                int k=g.phase();
                if(a.room==1&&a.rig.sink>=1){tagPort(high,"高位",ice);tagPort(low,"低位",gold);}
                if(a.room==2&&g.backlight<.15f){tagPort(redPort,"红闸",C(255,139,126));tagPort(bluePort,"蓝泵",ice);}
                if(a.room==3){tagPort(pilot,"引导",C(255,139,126));tagPort(targetSun,"中央",ice);}
                #include "aim.inl"
                float progress=k==4?sat(a.stable/(room==1?1.2f:1.25f)):
                    k==1&&room==1?a.bridge:k==1&&room==2?net.door:k==2&&room==3?net.shutter:0;
                if(g.closeUp()){
                    #include "port_hud.inl"
                }
                if(progress>0)box(px,py+34+ph-3,pw*progress,3,ice);
            }
            if(g.walking()){
                auto line=(a.won||g.hints||(g.nearby()&&g.phase()!=2)||g.stamp>0&&g.resetAsk>0)?g.tip():cue.help;
                if(line.empty())line=cue.help;
                if(big&&g.stamp<=0&&!g.hints&&g.closeUp()){
                    if(room==1&&a.latched&&a.rig.lift==1&&!a.withdrawn&&g.phase()==3)
                        line="左拖画面调镜，观察竖线与青色区域    ·    Shift 精调";
                    if(room==3&&g.phase()==2&&g.chosen==2)
                        line="左拖画面调整蓝镜，让蓝光接替引导环供能";
                }
                box(w*.5f-309,h-107,618,42,ink);box(w*.5f-309,h-107,3,42,gold);
                label(line,w*.5f,h-95,17,white,true,.5f);
                label(big?"左拖   调镜     Shift   精调":"WASD   行走     右拖   环视",36,h-43,15,white);
                std::string monitor=!feedReady?"":g.feedMode==0?"G   开启监看":big?"G   收起监看":"G   光路与近景";
                label("T   看向目标      "+monitor+"      Tab   俯视      H   提示",w*.5f,h-43,15,white,false,.5f);
                if(g.stamp>0&&g.resetAsk<=0&&!a.won&&!big&&!g.debug)label(g.message,36,111,14,ice,true);
                label(big?"L  追光    Esc  收起":"L  追光    B  监看    Esc  暂停",w-36,h-43,15,white,false,1);
            }else{
