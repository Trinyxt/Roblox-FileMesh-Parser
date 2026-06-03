#pragma once
#include <Math/Mathematics.h>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

namespace rbx
{

    enum class FileMeshFormat
    {
        Version100 = 0,
        Version101,
        Version200,
        Version300,
        Version301,
        Version400,
        Version401,
        Version500,
        Version600,
        Version700,
        Unknown,
    };

    struct FileMesh
    {
        std::vector<Vector3> vertices;
        std::vector<uint32_t> indices;

        bool ExportToOBJ(const std::string &filename)
        {
            std::ofstream file(filename);
            if (!file.is_open())
                return false;

            for (const auto &vertex : this->vertices)
            {
                file << "v " << vertex.x << " " << vertex.y << " " << vertex.z << "\n";
            }

            file << "\n";

            for (size_t i = 0; i + 2 < indices.size(); i += 3)
            {
                file << "f " << (indices[i] + 1) << " " << (indices[i + 1] + 1) << " " << (indices[i + 2] + 1) << "\n";
            }

            file.close();
            return true;
        }
    };

    class FileMeshParser
    {
      public:
        auto ParseMesh(const std::string &content) -> std::optional<FileMesh>;

      private:
        auto ReadMeshVersion(const std::string &content) -> FileMeshFormat;

        auto ParseV1(const std::string &content, bool isRevision) -> std::optional<FileMesh>;
        auto ParseV2(const std::string &content) -> std::optional<FileMesh>;
        auto ParseV3(const std::string &content, bool isRevision) -> std::optional<FileMesh>;
        auto ParseV4(const std::string &content, bool isRevision) -> std::optional<FileMesh>;
        auto ParseV5(const std::string &content) -> std::optional<FileMesh>;
        auto ParseV6(const std::string &content) -> std::optional<FileMesh>;
        // auto ParseV7(const std::string& content, bool) -> std::optional<FileMesh>;
    };

} // namespace rbx
