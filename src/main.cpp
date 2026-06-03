#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

// FileMesh Parser
#include "MeshParser/FileMeshParser.h"

int main(int argc, char *argv[])
{
    std::string filePathStr;
    for (int i = 1; i < argc; i++)
    {
        std::string arg = argv[i];

        if (arg == "--mesh" && i + 1 < argc)
        {
            filePathStr = argv[i + 1];
            i++;
        }
    }

    std::filesystem::path filePath = filePathStr;
    if (std::filesystem::exists(filePath))
    {
        std::cout << "Loaded mesh file\n";
    }
    else
    {
        std::cout << "Path of mesh file was wrong\n";
        return 1;
    }

    std::ifstream ifs(filePath, std::ios::binary);
    std::string content((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());

    // parse
    rbx::FileMeshParser rbxParser;
    std::optional<rbx::FileMesh> mesh = rbxParser.ParseMesh(content);

    // save result
    if (mesh)
    {
        mesh->ExportToOBJ(filePath.filename().string() + ".obj");
    }

    return 0;
}
