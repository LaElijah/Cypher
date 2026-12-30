#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "Application.h"

enum COMMANDS { HELP,
    DEFAULT,
    PATH_START };

/**
 * Generates a new Project Folder and .meta file.
 *
 * @returns Path to .meta file.
 */
std::string getNewProjectPath(char* path);

// Application IN
int main(int argc, char* argv[])
{
    // Set up
    Core::Application app = Core::GLFWApplication();

    // Handle command line arguments
    if (argv[1] != NULL) {
        std::string command = std::string(argv[1]);

        if (command.compare("h") == 0 || command.compare("h") == 0)
            std::cout << "COMMANDS" << std::endl;
        else if (command.compare("d") == 0 || command.compare("D") == 0)
            app.start(std::filesystem::weakly_canonical(
                std::string(argv[0]) + "/../../cypher-launcher/Projects/default.meta"));
        else
            app.start(std::string(argv[1]) + ".meta");
    } else if (argv[1] == NULL)
        app.start(getNewProjectPath(argv[0]));

    return 0;
}

std::string getNewProjectPath(char* path)
{
    std::ostringstream nameStream;
    std::string execPath = std::filesystem::weakly_canonical(std::string(path) + "/..");
    std::string projects = std::filesystem::weakly_canonical(
        execPath + "/../cypher-launcher/Projects/");

    std::time_t now = std::time(nullptr);
    std::tm* local = std::localtime(&now);

    nameStream << (local->tm_mon + 1) << "-" << (local->tm_mday) << "-"
               << (1900 + local->tm_year) << "::" << local->tm_hour << ":"
               << local->tm_min << ":" << local->tm_sec;

    std::string name = nameStream.str();
    std::string filename = name + ".meta";
    std::string directory = projects + "/" + name;

    std::filesystem::copy(execPath + "data/defaults/newProject", directory,
        std::filesystem::copy_options::recursive | std::filesystem::copy_options::overwrite_existing);

    std::ofstream outFile(directory + "/,,/" + filename);

    if (!outFile.is_open()) {
        throw std::invalid_argument("Couldn't save project file");
    }

    outFile << "{\"DirectoryPath\":\"" + projects + "/" + name + "\"" + ",\"Name\":\"" + name + "\"}\n";
    outFile.close();

    return std::filesystem::weakly_canonical(directory + "/../" + filename);
}