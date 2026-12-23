  // Driver's dispatch card. This is deliberately separate from the passenger's paid ride meter.
  float yellowMeter(float y) {
    using Y=YellowShift;const auto&m=missions.yellow;const int st=missions.st;
    const bool searching=st==Y::SEARCH,offer=st==Y::OFFER,pick=st==Y::PICKUP,release=st==Y::RELEASE,ride=st==Y::METER;
    const float x=28,w=std::min(323.f,ink.W*.44f),h=ride?(m.eventLive?181.f:154.f):searching||release?101.f:139.f;
    const unsigned amber=0xffcb49,mint=0x8be4c6,night=0x1a2327;
    ink.plate(x,y,w,h,.96f,7);ink.box(x,y,w,26,4,C(amber));
    for(int col=0;col<6;col++)for(int row=0;row<2;row++)if(((col+row)&1)==0)
      ink.box(x+8+col*5,y+8+row*5,5,5,0,C(night));
    ink.text(FN_CAPS,15,x+45,y+13,C(night),"YELLOW SHIFT");
    ink.text(FN_DIN,13,x+w-11,y+13,C(night),fmt("%02d RUNS  /  $%ld",m.deliveries,missions.shift),1);
    auto line=[&](Face face,float size,float dy,unsigned color,const std::string&s){ink.fit(face,size,x+12,y+dy,C(color),s,w-24);};
    if(searching||release){
      line(FN_CAPS,13,43,mint,searching?"DISPATCH   /   VACANT":m.lastPaid?"METER CLOSED   /   DELIVERED":"DISPATCH   /   RELEASED");
      line(FN_BODY,18,64,Ink::PAPER,searching?"Cruise for the next raised hand.":m.lastPaid?fmt("Paid $%d. Passenger stepping out.",m.lastPaid):m.end?"Off duty after the door closes.":"No charge. Next hail coming up.");
      line(FN_CAPS,13,85,amber,"E  End shift");
    }else if(offer||pick){
      line(FN_CAPS,13,42,mint,offer?fmt("CURBSIDE CALL   /   $%d BASE + TIP",m.base):"FARE ACCEPTED   /   PICKUP");
      line(FN_STEN,21,66,Ink::PAPER,Y::name(m.taste));
      line(FN_BODY,15,88,Ink::PAPER,m.dest.name+"  /  "+Y::distance(m.metres));
      line(FN_CAPS,12,105,0xc0c9c6,Y::sign(m.taste));
      line(FN_CAPS,14,124,amber,offer?"ENTER  Take fare       X  Pass       E  Off duty":"Stop by the arrow to board     /     M  Map");
    }else{
      line(FN_CAPS,13,42,mint,m.unpaidExit?"PULL OVER   /   NO CHARGE":fmt("METER OPEN   /   $%d BASE + TIP",m.base));
      line(FN_STEN,20,63,Ink::PAPER,m.dest.name);
      line(FN_BODY,14,82,Ink::PAPER,std::string(Y::name(m.taste))+"   /   "+Y::sign(m.taste));
      const unsigned hue=m.stress>=72?0xff785f:m.stress>=40?amber:mint;
      ink.text(FN_CAPS,13,x+12,y+102,C(hue),"FED UP");
      ink.text(FN_DIN,14,x+w-12,y+102,C(hue),fmt("%d%%",int(m.stress+.5f)),1);
      const float inner=w-24,cell=(inner-9*3)/10;
      ink.box(x+12,y+115,inner,6,2,C(0x3e4b50));
      for(int k=0;k<10;++k){
        float f=sat(m.stress*.10f-float(k));if(f>0)ink.box(x+12+k*(cell+3),y+115,cell*f,6,1,C(hue));
        if(k<9)ink.box(x+12+k*(cell+3)+cell,y+115,3,6,0,C(night));
      }
      if(m.eventLive){
        line(FN_CAPS,13,136,amber,Y::extraName(m.extra));line(FN_BODY,15,154,Ink::PAPER,yellowEventText(m));
        line(FN_CAPS,12,170,0xaab8b6,"M  Route        E  End shift");
      }else line(FN_CAPS,13,138,m.unpaidExit?0xffa887:amber,m.unpaidExit?"Stop somewhere safe to let the rider out":m.eventDone?yellowEventText(m):"Stop inside the green ring     /     M  Route");
    }
    take(x,y,w,h);return y+h+9;
  }
