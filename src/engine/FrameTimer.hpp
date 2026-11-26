#ifndef FrameTimer_hpp
#define FrameTimer_hpp

namespace gps {

    // Measures the time between frames (dt) and limits the frame rate.
    //
    // Usage in the main loop:
    //     timer.start();                     // once, before the loop
    //     while (...) {
    //         float dt = timer.tick();       // first thing in the frame
    //         ... update with dt, render ...
    //         timer.waitForNextFrame();      // last thing in the frame
    //     }
    class FrameTimer {

    public:
        // maxFps = 0 -> unlimited
        explicit FrameTimer(double maxFps = 120.0);

        void start();

        // seconds since the previous tick(), capped at MAX_DT so a stall
        // (window drag, breakpoint) doesn't make everything jump
        float tick();

        // sleeps / spins until 1 / maxFps seconds have passed since tick()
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
