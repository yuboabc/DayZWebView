// Native callbacks refer to a single short MP4. DZWebVideo owns the public
// timeline and dispatches events for the whole film, never for a part boundary.
class DZWVideoSlot : Managed
{
    VideoWidget Movie;
    int Number = -1;
    bool Ready;
    bool Accepted;
    bool Error;
    bool Seeking;
    bool Buffering;

    void DZWVideoSlot(VideoWidget widget)
    {
        Movie = widget;
        Movie.SetCallback(VideoCallback.ON_LOAD, Loaded);
        Movie.SetCallback(VideoCallback.ON_ERROR, Failed);
        Movie.SetCallback(VideoCallback.ON_SEEK, Seeked);
        Movie.SetCallback(VideoCallback.ON_BUFFERING_START, Wait);
        Movie.SetCallback(VideoCallback.ON_BUFFERING_END, Resume);
    }

    protected void Loaded() { Ready = true; }
    protected void Failed() { Error = true; }
    protected void Seeked() { Seeking = false; }
    protected void Wait() { Buffering = true; }
    protected void Resume() { Buffering = false; }

    void Clear()
    {
        if (Number >= 0)
            Movie.Unload();
        Number = -1;
        Ready = false;
        Accepted = false;
        Error = false;
        Seeking = false;
        Buffering = false;
    }

    void Open(int number, string path)
    {
        Clear();
        Number = number;
        Movie.Load(path, false);
    }

    void Seek(int offset, bool preload)
    {
        Seeking = true;
        Movie.SetTime(offset, preload);
    }
}
