#include "Mesh.hpp"

#include "../Maths/Maths.hpp"

#define VERTEX_INDEX 0
#define UV_INDEX 1
#define NORMAL_INDEX 2

namespace Raytracer {
    void MeshBounds::grow(const Triangle& triangle) {
        minValue = Vector3::min(minValue, triangle.a);
        minValue = Vector3::min(minValue, triangle.b);
        minValue = Vector3::min(minValue, triangle.c);
        
        maxValue = Vector3::max(maxValue, triangle.a);
        maxValue = Vector3::max(maxValue, triangle.b);
        maxValue = Vector3::max(maxValue, triangle.c);
    }

    bool Mesh::read(Mesh* mesh, const std::string& filepath) {
        ObjFile file(filepath);
        
        if (!file.isOpen() || file.getTriangles().size() < 1) {
            return false;
        }
        
        mesh->triangles = file.getTriangles();
        mesh->objFilePath = filepath;
        
        return true;
    }

    uint32_t Mesh::calculateBVHDepth() {
        uint32_t v = (uint32_t)std::ceil(2.5 * std::log2((double)triangles.size() / 12.0) - 1.0);
        if (triangles.size() > 0) bvhDepth = std::clamp(v, (uint32_t)1, std::min((uint32_t)32, (uint32_t)triangles.size()));
        return bvhDepth;
    }

    ObjFile::ObjFile(const std::string& path) : input(path) {
        if (input.is_open()) {
            read();
        }
    }

    void ObjFile::read() {
        std::string line;
        while (std::getline(input, line)) {
            readAttribute(line);
        }
    }
    
    void ObjFile::readAttribute(const std::string& contents) {
        std::stringstream stringStream(contents);
        std::string type;
        
        stringStream >> type;
        
        if (type == "f") {
            std::string a;
            std::string b;
            std::string c;
            
            stringStream >> a >> b >> c;
            
            auto aIndices = readValue(a);
            auto bIndices = readValue(b);
            auto cIndices = readValue(c);
            
            Triangle triangle;
            
            triangle.a = verticies[aIndices[VERTEX_INDEX] - 1];
            triangle.b = verticies[bIndices[VERTEX_INDEX] - 1];
            triangle.c = verticies[cIndices[VERTEX_INDEX] - 1];
            
            if (aIndices[UV_INDEX] > 0) {
                triangle.uvA = uvs[aIndices[UV_INDEX] - 1];
                triangle.uvB = uvs[bIndices[UV_INDEX] - 1];
                triangle.uvC = uvs[cIndices[UV_INDEX] - 1];
            }
            
            if (aIndices[NORMAL_INDEX] > 0) {
                triangle.normalA = normals[aIndices[NORMAL_INDEX] - 1];
                triangle.normalB = normals[bIndices[NORMAL_INDEX] - 1];
                triangle.normalC = normals[cIndices[NORMAL_INDEX] - 1];
            }
            
            triangles.push_back(triangle);
        }
        else if (type == "v") {
            Vector3 vertex;
            stringStream >> vertex.x >> vertex.y >> vertex.z;
            verticies.push_back(vertex);
        }
        else if (type == "vn") {
            Vector3 normal;
            stringStream >> normal.x >> normal.y >> normal.z;
            normals.push_back(normal * -1.0f);
        }
        else if (type == "vt") {
            Vector2 uv;
            stringStream >> uv.u >> uv.v;
            uvs.push_back(uv);
        }
    }

    std::array<uint32_t, 3> ObjFile::readValue(const std::string& value) {
        std::stringstream stringStream(value);
        std::string str;
        
        std::array<uint32_t, 3> values = { 0, 0, 0 };
        
        size_t index = 0;
        while(std::getline(stringStream, str, '/')) {
            if (str != "") values[index] = std::stoi(str);
            ++index;
        }
        
        return values;
    }
}
