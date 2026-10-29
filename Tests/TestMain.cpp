#include <iostream>

#include <juce_core/juce_core.h>

int main(int argc, char** argv)
{
    juce::UnitTestRunner runner;
    juce::ignoreUnused(argc, argv);
    runner.runAllTests();

    int failures = 0;
    for (int i = 0; i < runner.getNumResults(); ++i)
    {
        if (auto* result = runner.getResult(i))
        {
            failures += result->failures;
            std::cout << result->unitTestName << " / " << result->subcategoryName
                      << ": " << result->passes << " passed, "
                      << result->failures << " failed\n";
        }
    }

    return failures == 0 ? 0 : 1;
}
