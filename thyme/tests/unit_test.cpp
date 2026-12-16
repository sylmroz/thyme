#include <boost/ut.hpp>

#include <vector>

import th.core.events;

auto main() -> int {
    using namespace boost::ut;
    "module_test"_test = [] -> void {
        expect(1 + 1 == 2_i);
    };

    const auto handler = [](const th::WindowResizedEvent& event) -> void {
        expect(event.height == 920_i);
    };

    std::vector<std::function<void(const th::WindowResizedEvent&)>> handlers;
    handlers.push_back(handler);

    th::WindowResizedEventHandler window_resized_event_handler;
    for (auto& h:handlers) {
        window_resized_event_handler.subscribe(h);
    }
    "resize_test"_test = [&window_resized_event_handler] -> void {
        window_resized_event_handler.invoke(th::WindowResizedEvent{ .width = 0, .height = 920 });
    };
    return 0;
}