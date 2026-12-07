#include "VisualizerConfig.h"
#include "framereceiver.h"
#include "serial_port_win.h"
#include "pointConversion.h"
#include "pointQueue.h"
#include "renderer.h"

#include <iostream>
#include <chrono>
#include <thread>
#include <atomic>

int main() {
    std::atomic<bool> running{true};
    PointQueue queue;

    std::thread rxThread([&] {
        SerialPort port("COM9", 115200);
        FrameReceiver rx;
        uint8_t bytes[256];
        while (running) {
            const size_t bytesRead = port.read(bytes, sizeof(bytes));
            for (size_t i = 0; i < bytesRead; ++i) {
                if (rx.feed(bytes[i]) == Result::Valid)
                    queue.push(frameToPoint(rx.getFrame()));
            }
        }
    });

    Renderer renderer(queue);   // takes a reference, drains it each frame
    renderer.run();             // blocks on the main thread until the window closes

    running = false;
    rxThread.join();
}

