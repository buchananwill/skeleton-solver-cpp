// A data race, which the gate's ThreadSanitizer row must report (interactive demo exit decision 23).
#include <thread>

int main()
{
    int shared = 0;
    {
        std::jthread const writer{[&shared] { ++shared; }};
        ++shared;
    }
    return 0;
}
