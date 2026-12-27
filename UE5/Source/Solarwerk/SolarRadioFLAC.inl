// Decode loose Win64 files directly from disk. No second compressed buffer
// and no UObject or audio device access on the worker thread.
namespace solarradio
{
template<class Buffer> struct Track
{
    Buffer& PCM;
    FLAC__uint64 Frames=0;
    bool Failed=false;

    static FLAC__StreamDecoderWriteStatus Write(const FLAC__StreamDecoder* Decoder,
        const FLAC__Frame* Frame,const FLAC__int32* const Channels[],void* Context)
    {
        auto& Audio=*static_cast<Track*>(Context);
        const auto& H=Frame->header;
        const auto Total=FLAC__stream_decoder_get_total_samples(Decoder);
        // Reject incompatible or truncated tracks instead of playing them
        // at the wrong speed or looping a partial decode.
        if(Audio.Failed || H.channels!=2 || H.bits_per_sample!=16 || H.sample_rate!=48000 ||
           Total<48000 || Total>0x7fffffffu/4 || Audio.Frames+H.blocksize>Total)
            return FLAC__STREAM_DECODER_WRITE_STATUS_ABORT;
        // Preallocate a normal-length track, but never trust a large claimed
        // duration until those samples have actually been decoded.
        if(!Audio.Frames) Audio.PCM.Reserve(int((Total>6000000?6000000:Total)*4));
        const int Start=Audio.PCM.AddUninitialized(int(H.blocksize*4));
        auto* Dest=Audio.PCM.GetData()+Start;
        for(unsigned I=0;I<H.blocksize;++I)
        {
            const auto L=FLAC__uint16(Channels[0][I]),R=FLAC__uint16(Channels[1][I]);
            *Dest++=FLAC__byte(L);
            *Dest++=FLAC__byte(L>>8);
            *Dest++=FLAC__byte(R);
            *Dest++=FLAC__byte(R>>8);
        }
        Audio.Frames+=H.blocksize;
        return FLAC__STREAM_DECODER_WRITE_STATUS_CONTINUE;
    }
    static void Error(const FLAC__StreamDecoder*,FLAC__StreamDecoderErrorStatus,void* Context)
    {
        static_cast<Track*>(Context)->Failed=true;
    }
};

template<class Buffer> bool Decode(const char* Path,Buffer& PCM)
{
    using Reader=Track<Buffer>;
    Reader Audio{PCM};
    auto* Decoder=FLAC__stream_decoder_new();
    if(!Decoder) return false;
    bool Valid=false;
    if(FLAC__stream_decoder_set_md5_checking(Decoder,true) &&
       FLAC__stream_decoder_init_file(Decoder,Path,Reader::Write,nullptr,Reader::Error,&Audio)==FLAC__STREAM_DECODER_INIT_STATUS_OK)
    {
        const bool Complete=FLAC__stream_decoder_process_until_end_of_stream(Decoder) &&
            !Audio.Failed && Audio.Frames>0 && Audio.Frames==FLAC__stream_decoder_get_total_samples(Decoder);
        Valid=FLAC__stream_decoder_finish(Decoder) && Complete;
    }
    FLAC__stream_decoder_delete(Decoder);
    if(!Valid) PCM.Empty();
    return Valid;
}
}
