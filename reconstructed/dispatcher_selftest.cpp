// Build and run check for the dispatcher: resolves the primitives, finds a
// live target, and stops short of injecting. Nothing is opened for write.
#include "dispatcher.hpp"
#include <cstdio>

int main() {
    potassium::inject::Target target;
    const bool found = potassium::inject::FindProcess("explorer", &target);
    std::printf("find explorer     : %s", found ? "yes" : "no");
    if (found) std::printf(" (pid %lu)", static_cast<unsigned long>(target.pid));
    std::printf("\n");

    const bool missing = potassium::inject::FindProcess("nope-not-a-process", &target);
    std::printf("find missing image: %s\n", missing ? "yes" : "no");

    for (auto status : {potassium::inject::Status::TargetNotFound,
                        potassium::inject::Status::OpenFailed,
                        potassium::inject::Status::LoaderFailed}) {
        std::printf("describe %d        : %s\n", static_cast<int>(status),
                    potassium::inject::Describe(status));
    }
    return found && !missing ? 0 : 1;
}
