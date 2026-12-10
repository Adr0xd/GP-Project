#ifndef FrameTimer_hpp
#define FrameTimer_hpp

namespace gps {

    // time between frames (dt) and fps limit
    // use:
    // timer.start();                     // once before the loop
    //     while (...) {
    // float dt = timer.tick();       // first in the frame
    //         ... update with dt, render ...
    // timer.waitForNextFrame();      // last in the frame
    //     }
    class FrameTimer {

    public:
        // maxFps = 0 -> unlimited
        explicit FrameTimer(double maxFps = 120.0);

        void start();

        // seconds since the last tick(), max MAX_DT
        // so a freeze (dragging the window) doesnt make things jump
        float tick();

        // wait until 1 / maxFps passed since tick()
        void waitForNextFrame() const;

        void setMaxFps(double fps);
        double getMaxFps() const;

    private:
        static constexpr float MAX_DT = 0.1f;

        double maxFps;
        double frameStart = 0.0;
        double lastTime = 0.0;
    };
}

#endif /* FrameTimer_hpp */
