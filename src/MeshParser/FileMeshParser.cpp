#include "FileMeshParser.h"

#ifdef MESHPARSERSUPPORTV7
#include <draco/compression/decode.h>
#include <draco/core/decoder_buffer.h>
#include <draco/mesh/mesh.h>
#endif

namespace rbx
{
    auto FileMeshParser::ParseMesh(const std::string &content) -> std::optional<FileMesh>
    {
        // Get Mesh Version
        FileMeshFormat format = ReadMeshVersion(content);
        FileMesh extractedMesh;

        if (format == FileMeshFormat::Unknown)
            return std::nullopt;

        if (format == FileMeshFormat::Version100 || format == FileMeshFormat::Version101)
            extractedMesh = *ParseV1(content, format == FileMeshFormat::Version101);
        if (format == FileMeshFormat::Version200)
            extractedMesh = *ParseV2(content);
        if (format == FileMeshFormat::Version300 || format == FileMeshFormat::Version301)
            extractedMesh = *ParseV3(content, format == FileMeshFormat::Version301);
        if (format == FileMeshFormat::Version400 || format == FileMeshFormat::Version401)
            extractedMesh = *ParseV4(content, format == FileMeshFormat::Version401);
        if (format == FileMeshFormat::Version500)
            extractedMesh = *ParseV5(content);
        if (format == FileMeshFormat::Version600)
            extractedMesh = *ParseV6(content);
            
#ifdef MESHPARSERSUPPORTV7
        if (format == FileMeshFormat::Version700)
            extractedMesh = *ParseV7(content);
#endif

        return extractedMesh;
    }

    auto FileMeshParser::ParseV1(const std::string &content, bool isRevision) -> std::optional<FileMesh>
    {
        FileMesh mesh;
        size_t offset = 13; // skip version

        size_t end = content.find('\n', offset);
        if (end == std::string::npos)
            return std::nullopt;
        int numFaces = std::stoi(content.substr(offset, end - offset));

        // data start
        offset = end + 1;

        // For every face defined in the mesh, there are 3 vertex points that make it up.
        // Each vertex point contains 3 Vector3 pairs, representing the Position , Normal, and UV respectively.
        // Thus, you should expect to read num_faces * 9 concatenated Vector3 pairs in the (data…) line.
        uint32_t vertexIndex = 0;
        for (int face = 0; face < numFaces; face++)
        {
            for (int vertex = 0; vertex < 3; vertex++)
            {
                // since there are 3 indices in a face we assign an index to each vertex since there are 3 vertices for
                // each face
                auto ReadPair = [&]() -> Vector3
                {
                    const char *base = content.c_str();
                    char *endPtr;
                    Vector3 result;

                    offset++;

                    result.x = std::strtof(base + offset, &endPtr);
                    offset = endPtr - base;
                    if (content[offset] == ',')
                        offset++;

                    result.y = std::strtof(base + offset, &endPtr);
                    offset = endPtr - base;
                    if (content[offset] == ',')
                        offset++;

                    result.z = std::strtof(base + offset, &endPtr);
                    offset = endPtr - base;

                    offset++; // ] at end
                    return result;
                };

                auto position = ReadPair();
                auto normals = ReadPair();
                auto uvs = ReadPair();

                if (!isRevision)
                {
                    position.x *= 0.5f;
                    position.y *= 0.5f;
                    position.z *= 0.5f;
                }

                mesh.vertices.emplace_back(position);
                mesh.indices.push_back(vertexIndex++);
            }
        }
        return mesh;
    }

    template <typename T>
    auto ReadBytes(int &offset, const uint8_t *data) -> T
    {
        T v;
        std::memcpy(&v, data + offset, sizeof(v));
        offset += sizeof(v);
        return v;
    };
    auto FileMeshParser::ParseV2(const std::string &content) -> std::optional<FileMesh>
    {
        FileMesh mesh;
        const uint8_t *data = reinterpret_cast<const uint8_t *>(content.data());

        int offset = content.find('\n');
        if (offset == std::string::npos)
            return std::nullopt;

        offset += 1;

        // header
        uint16_t sizeof_FileMeshHeaderV2 = ReadBytes<uint16_t>(offset, data);
        uint8_t sizeof_FileMeshVertex = ReadBytes<uint8_t>(offset, data);
        uint8_t sizeof_FileMeshFace = ReadBytes<uint8_t>(offset, data);
        uint32_t numVerts = ReadBytes<uint32_t>(offset, data);
        uint32_t numFaces = ReadBytes<uint32_t>(offset, data);

        if (sizeof_FileMeshVertex != 36 && sizeof_FileMeshVertex != 40)
            return std::nullopt;

        std::vector<Vector3> vertices;
        for (uint32_t vertexI = 0; vertexI < numVerts; vertexI++)
        {
            float saved = offset;
            Vector3 vertex;
            vertex.x = ReadBytes<float>(offset, data);
            vertex.y = ReadBytes<float>(offset, data);
            vertex.z = ReadBytes<float>(offset, data);
            offset = saved + sizeof_FileMeshVertex;

            vertices.push_back(vertex);
        }

        std::vector<uint32_t> indices(numFaces * 3);
        for (uint32_t i = 0; i < numFaces; i++)
        {
            auto star = offset;
            uint32_t f = ReadBytes<uint32_t>(offset, data);
            uint32_t s = ReadBytes<uint32_t>(offset, data);
            uint32_t t = ReadBytes<uint32_t>(offset, data);

            indices.emplace_back(f);
            indices.emplace_back(s);
            indices.emplace_back(t);
        }

        mesh.vertices.swap(vertices);
        mesh.indices.swap(indices);

        return mesh;
    }
    auto FileMeshParser::ParseV3(const std::string &content, bool isRevision) -> std::optional<FileMesh>
    {
        FileMesh mesh;
        const uint8_t *data = reinterpret_cast<const uint8_t *>(content.data());

        int offset = content.find('\n');
        if (offset == std::string::npos)
            return std::nullopt;

        offset += 1;

        // header
        uint16_t sizeof_FileMeshHeaderV3 = ReadBytes<uint16_t>(offset, data);
        uint8_t sizeof_FileMeshVertex = ReadBytes<uint8_t>(offset, data);
        uint8_t sizeof_FileMeshFace = ReadBytes<uint8_t>(offset, data);
        uint16_t sizeof_LodOffset = ReadBytes<uint16_t>(offset, data);
        uint16_t numLodOffsets = ReadBytes<uint16_t>(offset, data);
        uint32_t numVerts = ReadBytes<uint32_t>(offset, data);
        uint32_t numFaces = ReadBytes<uint32_t>(offset, data);

        std::cout << "numLodOffsets: " << numLodOffsets << "\n";

        if (sizeof_FileMeshVertex != 36 && sizeof_FileMeshVertex != 40)
            return std::nullopt;

        std::vector<Vector3> vertices;
        for (uint32_t vertexI = 0; vertexI < numVerts; vertexI++)
        {
            float saved = offset;
            Vector3 vertex;
            vertex.x = ReadBytes<float>(offset, data);
            vertex.y = ReadBytes<float>(offset, data);
            vertex.z = ReadBytes<float>(offset, data);
            offset = saved + sizeof_FileMeshVertex;

            vertices.push_back(vertex);
        }

        std::vector<uint32_t> indices;
        indices.reserve(numFaces * 3);
        for (uint32_t i = 0; i < numFaces; i++)
        {
            uint32_t f = ReadBytes<uint32_t>(offset, data);
            uint32_t s = ReadBytes<uint32_t>(offset, data);
            uint32_t t = ReadBytes<uint32_t>(offset, data);

            indices.push_back(f);
            indices.push_back(s);
            indices.push_back(t);
        }

        std::vector<uint32_t> lodOffsets;
        lodOffsets.reserve(numLodOffsets);
        for (uint32_t i = 0; i < numLodOffsets; i++)
        {
            uint32_t lodOffset = ReadBytes<uint32_t>(offset, data);
            lodOffsets.push_back(lodOffset);
        }

        mesh.vertices.swap(vertices);

        for (int i = 0; i < lodOffsets[1]; i++)
        {
            mesh.indices.push_back(indices[i * 3]);
            mesh.indices.push_back(indices[i * 3 + 1]);
            mesh.indices.push_back(indices[i * 3 + 2]);
        }

        return mesh;
    }
    auto FileMeshParser::ParseV4(const std::string &content, bool isRevision) -> std::optional<FileMesh>
    {
        FileMesh mesh;
        const uint8_t *data = reinterpret_cast<const uint8_t *>(content.data());

        int offset = content.find('\n');
        if (offset == std::string::npos)
            return std::nullopt;

        offset += 1;

        struct FileMeshVertex
        {
            float px, py, pz; // Position
            float nx, ny, nz; // Normal
            float tu, tv;     // UV

            int8_t tx, ty, tz, ts;
            uint8_t r, g, b, a;
        };
        struct FileMeshFace
        {
            uint32_t a, b, c;
        };
        struct FileMeshSkinning
        {
            uint8_t subsetIndices[4];
            uint8_t boneWeights[4];
        };

        // header
        uint16_t sizeof_FileMeshHeaderV4 = ReadBytes<uint16_t>(offset, data);
        uint16_t lodType = ReadBytes<uint16_t>(offset, data);
        uint32_t numVerts = ReadBytes<uint32_t>(offset, data);
        uint32_t numFaces = ReadBytes<uint32_t>(offset, data);
        uint16_t numLodOffsets = ReadBytes<uint16_t>(offset, data);
        uint16_t numBones = ReadBytes<uint16_t>(offset, data);
        uint32_t sizeof_boneNames = ReadBytes<uint32_t>(offset, data);
        uint16_t numSubsets = ReadBytes<uint16_t>(offset, data);
        uint8_t numHighQualityLODs = ReadBytes<uint8_t>(offset, data);
        offset += sizeof(uint8_t);

        std::vector<Vector3> vertices;
        vertices.reserve(numVerts);
        for (int i = 0; i < numVerts; i++)
        {
            FileMeshVertex vertex = ReadBytes<FileMeshVertex>(offset, data);
            vertices.push_back({vertex.px, vertex.py, vertex.pz});
        }

        if (numBones > 0)
            offset += sizeof(FileMeshSkinning) * numVerts;

        // indices
        std::vector<uint32_t> indices;
        indices.reserve(numFaces * 3);
        for (uint32_t i = 0; i < numFaces; i++)
        {
            FileMeshFace face = ReadBytes<FileMeshFace>(offset, data);

            indices.push_back(face.a);
            indices.push_back(face.b);
            indices.push_back(face.c);
        }

        std::vector<uint32_t> lodOffsets;
        lodOffsets.reserve(numLodOffsets);
        for (uint32_t i = 0; i < numLodOffsets; i++)
        {
            uint32_t lodOffset = ReadBytes<uint32_t>(offset, data);
            std::cout << "lod " << lodOffset << "\n";
            lodOffsets.push_back(lodOffset);
        }

        mesh.vertices.swap(vertices);

        for (int i = 0; i < lodOffsets[1]; i++)
        {
            mesh.indices.push_back(indices[i * 3]);
            mesh.indices.push_back(indices[i * 3 + 1]);
            mesh.indices.push_back(indices[i * 3 + 2]);
        }
        return mesh;
    }
    auto FileMeshParser::ParseV5(const std::string &content) -> std::optional<FileMesh>
    {
        FileMesh mesh;
        const uint8_t *data = reinterpret_cast<const uint8_t *>(content.data());

        int offset = content.find('\n');
        if (offset == std::string::npos)
            return std::nullopt;

        offset += 1;

        struct FileMeshVertex
        {
            float px, py, pz; // Position
            float nx, ny, nz; // Normal
            float tu, tv;     // UV

            int8_t tx, ty, tz, ts;
            uint8_t r, g, b, a;
        };
        struct FileMeshFace
        {
            uint32_t a, b, c;
        };
        struct FileMeshSkinning
        {
            uint8_t subsetIndices[4];
            uint8_t boneWeights[4];
        };

        // header
        uint16_t sizeof_FileMeshHeaderV4 = ReadBytes<uint16_t>(offset, data);
        uint16_t lodType = ReadBytes<uint16_t>(offset, data);
        uint32_t numVerts = ReadBytes<uint32_t>(offset, data);
        uint32_t numFaces = ReadBytes<uint32_t>(offset, data);
        uint16_t numLodOffsets = ReadBytes<uint16_t>(offset, data);
        uint16_t numBones = ReadBytes<uint16_t>(offset, data);
        uint32_t sizeof_boneNames = ReadBytes<uint32_t>(offset, data);
        uint16_t numSubsets = ReadBytes<uint16_t>(offset, data);
        uint8_t numHighQualityLODs = ReadBytes<uint8_t>(offset, data);
        offset += sizeof(uint8_t) + sizeof(uint32_t) * 2;

        std::vector<Vector3> vertices;
        vertices.reserve(numVerts);
        for (int i = 0; i < numVerts; i++)
        {
            FileMeshVertex vertex = ReadBytes<FileMeshVertex>(offset, data);
            vertices.push_back({vertex.px, vertex.py, vertex.pz});
        }

        if (numBones > 0)
            offset += sizeof(FileMeshSkinning) * numVerts;

        // indices
        std::vector<uint32_t> indices;
        indices.reserve(numFaces * 3);
        for (uint32_t i = 0; i < numFaces; i++)
        {
            FileMeshFace face = ReadBytes<FileMeshFace>(offset, data);

            indices.push_back(face.a);
            indices.push_back(face.b);
            indices.push_back(face.c);
        }

        std::vector<uint32_t> lodOffsets;
        lodOffsets.reserve(numLodOffsets);
        for (uint32_t i = 0; i < numLodOffsets; i++)
        {
            uint32_t lodOffset = ReadBytes<uint32_t>(offset, data);
            std::cout << "lod " << lodOffset << "\n";
            lodOffsets.push_back(lodOffset);
        }

        mesh.vertices.swap(vertices);

        for (int i = 0; i < lodOffsets[1]; i++)
        {
            mesh.indices.push_back(indices[i * 3]);
            mesh.indices.push_back(indices[i * 3 + 1]);
            mesh.indices.push_back(indices[i * 3 + 2]);
        }
        return mesh;
    }
    auto FileMeshParser::ParseV6(const std::string &content) -> std::optional<FileMesh>
    {
        FileMesh mesh;

        const uint8_t *data = reinterpret_cast<const uint8_t *>(content.data());

        int offset = content.find('\n');
        if (offset == std::string::npos)
            return std::nullopt;

        offset++;

        struct ChunkHeader
        {
            char chunkType[8];
            uint32_t chunkVersion;
            uint32_t size;
        };

        struct FileMeshVertex
        {
            float px, py, pz;
            float nx, ny, nz;
            float tu, tv;

            int8_t tx, ty, tz, ts;
            uint8_t r, g, b, a;
        };

        struct FileMeshFace
        {
            uint32_t a, b, c;
        };

        std::vector<uint32_t> allIndices;
        std::vector<uint32_t> lodOffsets;

        while (offset < content.size())
        {
            ChunkHeader chunk = ReadBytes<ChunkHeader>(offset, data);

            const int chunkStart = offset;
            const int chunkEnd = chunkStart + chunk.size;

            std::string type(chunk.chunkType, 8);

            if (type.compare(0, 8, "COREMESH") == 0)
            {
                uint32_t numVerts = ReadBytes<uint32_t>(offset, data);

                mesh.vertices.reserve(numVerts);

                for (uint32_t i = 0; i < numVerts; i++)
                {
                    FileMeshVertex v = ReadBytes<FileMeshVertex>(offset, data);

                    mesh.vertices.push_back({v.px, v.py, v.pz});
                }

                uint32_t numFaces = ReadBytes<uint32_t>(offset, data);

                allIndices.reserve(numFaces * 3);

                for (uint32_t i = 0; i < numFaces; i++)
                {
                    FileMeshFace f = ReadBytes<FileMeshFace>(offset, data);

                    allIndices.push_back(f.a);
                    allIndices.push_back(f.b);
                    allIndices.push_back(f.c);
                }
            }
            else if (type.compare(0, 4, "LODS") == 0)
            {
                uint16_t lodType = ReadBytes<uint16_t>(offset, data);

                uint8_t numHQ = ReadBytes<uint8_t>(offset, data);

                uint32_t numLodOffsets = ReadBytes<uint32_t>(offset, data);

                lodOffsets.reserve(numLodOffsets);

                for (uint32_t i = 0; i < numLodOffsets; i++)
                {
                    lodOffsets.push_back(ReadBytes<uint32_t>(offset, data));
                }
            }

            offset = chunkEnd;
        }

        uint32_t faceCount = mesh.indices.size() / 3;

        if (!lodOffsets.empty() && lodOffsets.size() > 1)
        {
            if (lodOffsets[1] > 0 && lodOffsets[1] <= faceCount)
            {
                faceCount = lodOffsets[1];
            }
            else
            {
                std::cout << "[V7][WARN] invalid LOD, ignoring\n";
            }
        }
        else
        {
            mesh.indices.swap(allIndices);
        }

        return mesh;
    }

#ifdef MESHPARSERSUPPORTV7
    auto FileMeshParser::ParseV7(const std::string &content) -> std::optional<FileMesh>
    {
        FileMesh mesh;

        const uint8_t *data = reinterpret_cast<const uint8_t *>(content.data());

        int offset = content.find('\n');
        if (offset == std::string::npos)
            return std::nullopt;

        offset++;

        struct ChunkHeader
        {
            char chunkType[8];
            uint32_t chunkVersion;
            uint32_t size;
        };

        std::vector<uint32_t> lodOffsets;

        while (offset < content.size())
        {
            ChunkHeader chunk = ReadBytes<ChunkHeader>(offset, data);

            const int chunkStart = offset;
            const int chunkEnd = chunkStart + chunk.size;

            std::string type(chunk.chunkType, 8);

            if (type.compare(0, 8, "COREMESH") == 0 && chunk.chunkVersion == 2)
            {
                uint32_t dracoSize = ReadBytes<uint32_t>(offset, data);

                const char *dracoData = reinterpret_cast<const char *>(data + offset);

                draco::DecoderBuffer buffer;
                buffer.Init(dracoData, dracoSize);

                draco::Decoder decoder;

                auto result = decoder.DecodeMeshFromBuffer(&buffer);

                if (!result.ok())
                    return std::nullopt;

                std::unique_ptr<draco::Mesh> dracoMesh = std::move(result).value();

                const draco::PointAttribute *posAttr = dracoMesh->GetNamedAttribute(draco::GeometryAttribute::POSITION);

                if (!posAttr)
                    return std::nullopt;

                mesh.vertices.reserve(dracoMesh->num_points());

                float position[3];

                for (draco::PointIndex i(0); i < dracoMesh->num_points(); ++i)
                {
                    posAttr->GetValue(posAttr->mapped_index(i), position);

                    mesh.vertices.push_back({position[0], position[1], position[2]});
                }

                mesh.indices.reserve(dracoMesh->num_faces() * 3);

                for (draco::FaceIndex i(0); i < dracoMesh->num_faces(); ++i)
                {
                    auto face = dracoMesh->face(i);

                    mesh.indices.push_back(face[0].value());
                    mesh.indices.push_back(face[1].value());
                    mesh.indices.push_back(face[2].value());
                }

                offset += dracoSize;
            }
            else if (type.compare(0, 4, "LODS") == 0)
            {
                uint16_t lodType = ReadBytes<uint16_t>(offset, data);

                uint8_t numHQ = ReadBytes<uint8_t>(offset, data);

                uint32_t numLodOffsets = ReadBytes<uint32_t>(offset, data);

                lodOffsets.reserve(numLodOffsets);

                for (uint32_t i = 0; i < numLodOffsets; i++)
                {
                    lodOffsets.push_back(ReadBytes<uint32_t>(offset, data));
                }
            }

            offset = chunkEnd;
        }

        if (!lodOffsets.empty())
        {
            uint32_t faceCount = lodOffsets.size() > 1 ? lodOffsets[1] : lodOffsets[0];

            if (faceCount * 3 < mesh.indices.size())
            {
                mesh.indices.resize(faceCount * 3);
            }
        }

        return mesh;
    }
#endif

    auto FileMeshParser::ReadMeshVersion(const std::string &content) -> FileMeshFormat
    {
        std::string strippedVersion = content.substr(0, 12);
        if (strippedVersion == "version 1.00")
            return FileMeshFormat::Version100;
        else if (strippedVersion == "version 1.01")
            return FileMeshFormat::Version101;
        else if (strippedVersion == "version 2.00")
            return FileMeshFormat::Version200;
        else if (strippedVersion == "version 3.00")
            return FileMeshFormat::Version300;
        else if (strippedVersion == "version 3.01")
            return FileMeshFormat::Version301;
        else if (strippedVersion == "version 4.00")
            return FileMeshFormat::Version400;
        else if (strippedVersion == "version 4.01")
            return FileMeshFormat::Version401;
        else if (strippedVersion == "version 5.00")
            return FileMeshFormat::Version500;
        else if (strippedVersion == "version 6.00")
            return FileMeshFormat::Version600;
        else if (strippedVersion == "version 7.00")
            return FileMeshFormat::Version700;

        return FileMeshFormat::Unknown;
    }

} // namespace rbx
