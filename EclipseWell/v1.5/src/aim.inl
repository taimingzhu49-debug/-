// Show the lateral error at the aperture or receiving plane, using the outgoing ray.
// It is only a sight. No alignment, power or hit is written back to the simulation.
                int band=room==1?0:room==2?net.filter:g.chosen;
                bool aim=room==1?k==3&&a.rig.slide==0&&a.rig.lift==1:
                    room==2?(k==0&&band==1)||(k==3&&band==2):
                    (k==1&&band==1)||(k==2&&band==2&&net.shutter>.62f)||(k==3&&band==1);
                if(aim&&!g.foldsBack()){ 
                    V goal=room==1?V{0,5.2f,1.5f}:room==2?(net.pin?bluePort:redPort):k==1?pilot:targetSun;
                    float radius=room==1?.40f:room==2?.50f:k==1?.54f:.64f;
                    for(auto it=path.parts.rbegin();it!=path.parts.rend();++it){
                        if(it->band!=band)continue;
                        V d=it->b-it->a;
                        if(d.x<.001f||dot(it->a-goal,X)>0)break;
                        float delta=(it->a+d*((goal.x-it->a.x)/d.x)).z-goal.z;
                        float center=px+pw*.5f,bottom=py+ph+34;
                        float range=pw*.414f,scale=range/5;
                        float dx=range*std::clamp(delta/5.f,-1.f,1.f);
                        box(px,bottom-25,pw,25,C(2,12,24,222));
                        box(center-range,bottom-13,range*2,1,C(130,156,179));
                        box(center-scale*radius,bottom-17,2*scale*radius,9,C(68,204,191,135));
                        box(center+dx-2,bottom-20,4,15,band==1?C(255,126,99):band==2?ice:gold);
                        label("左",px+12,bottom-16,14,white,true,.5f);
                        label("右",px+pw-12,bottom-16,14,white,true,.5f);
                        break;
                    }
                }
