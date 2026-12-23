  std::atomic<bool> waveOn{false}; std::thread waveWorker;
  void start() {
    prepare(); radio.start((double)(time(nullptr)%90000));
    WAVEFORMATEX fmt{}; fmt.wFormatTag=WAVE_FORMAT_PCM; fmt.nChannels=2; fmt.nSamplesPerSec=SR;
    fmt.wBitsPerSample=16;fmt.nBlockAlign=4;fmt.nAvgBytesPerSec=SR*4;
    if(waveOutOpen(&unit,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){unit=nullptr;return;}
    waveOn=true;waveWorker=std::thread([this]{
      constexpr int N=512,K=4;std::array<std::array<short,N*2>,K> samples{};std::array<WAVEHDR,K> hdr{};
      float left[N],right[N]; for(int i=0;i<K;i++){hdr[i].lpData=(char*)samples[i].data();hdr[i].dwBufferLength=N*4;waveOutPrepareHeader(unit,&hdr[i],sizeof(WAVEHDR));}
      int i=0;while(waveOn){auto& h=hdr[i];if(h.dwFlags&WHDR_INQUEUE){Sleep(2);continue;}Mixer::render(left,right,N);
      for(int j=0;j<N;j++){samples[i][j*2]=(short)(std::clamp(left[j],-1.f,1.f)*32767);samples[i][j*2+1]=(short)(std::clamp(right[j],-1.f,1.f)*32767);}
      if(waveOutWrite(unit,&h,sizeof h)!=MMSYSERR_NOERROR)break;i=(i+1)%K;}
      waveOutReset(unit);for(auto&h:hdr)waveOutUnprepareHeader(unit,&h,sizeof h);
    });
  }
  void stop(){waveOn=false;if(waveWorker.joinable())waveWorker.join();if(unit){waveOutClose(unit);unit=nullptr;}job=SX_N+3;join();radio.stop();}
