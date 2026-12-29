#include "Benchmarks.h"
#include "ScreenshotHelper.h"
#include "UnitTests/UnitTests.h"

String getVersion()
{
    return String (ProjectInfo::projectName) + " - " + ProjectInfo::versionString;
}

String getHelp()
{
    return String (ProjectInfo::projectName) + " Headless Interface:";
}

int main (int argc, char* argv[])
{
    std::cout << "Running " << ProjectInfo::projectName << " in headless mode..." << std::endl;

#if JUCE_MAC
    Process::setDockIconVisible (false); // hide dock icon
#endif
    ScopedJuceInitialiser_GUI scopedJuce; // creates MessageManager

    ConsoleApplication app;
    app.addVersionCommand ("--version", getVersion());
    app.addHelpCommand ("--help|-h", getHelp(), true);

    ScreenshotHelper screenshooter;
    app.addCommand (screenshooter);

    Benchmarks benchmarks;
    app.addCommand (benchmarks);

    UnitTests unitTests;
    app.addCommand (unitTests);

    return app.findAndRunCommand (argc, argv);
}
