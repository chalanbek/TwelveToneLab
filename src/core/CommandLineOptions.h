#pragma once

class CommandLineOptions{
public:
    CommandLineOptions(int argc = 0, char **argv = nullptr);
    bool Parse();
private:
};