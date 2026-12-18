#include "NifFile.hpp"
#include "Shaders.hpp"

#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

int main(int argc, char** argv) {
    fs::path outDir = (argc > 1)
        ? fs::path(argv[1])
        : fs::path("c:/Users/Mehdi/Desktop/SkyrimDivineTouch/dist/ArcaneRunes/meshes/ArcaneRunes");

    fs::create_directories(outDir);

    const std::vector<std::string> schools = {
        "fire", "frost", "shock", "restoration",
        "sun", "conjuration", "necromancy", "alteration",
        "illusion", "poison", "ward", "ritual"
    };
    const std::vector<std::string> layers = { "outer", "inner" };
    const std::vector<std::string> styles = { "", "_astral", "_minimal" };
    const std::vector<std::string> variants = { "", "_tint" };

    // Planar quad centered at (0,0,0) on XY plane, radius = 12.0 Skyrim units (~24cm diameter at scale 1.0)
    const float r = 12.0f;
    const std::vector<nifly::Vector3> verts = {
        { -r, -r, 0.0f },
        {  r, -r, 0.0f },
        {  r,  r, 0.0f },
        { -r,  r, 0.0f }
    };
    const std::vector<nifly::Triangle> tris = {
        { 0, 1, 2 },
        { 0, 2, 3 }
    };
    const std::vector<nifly::Vector2> uvs = {
        { 0.0f, 1.0f },
        { 1.0f, 1.0f },
        { 1.0f, 0.0f },
        { 0.0f, 0.0f }
    };
    const std::vector<nifly::Vector3> norms = {
        { 0.0f, 0.0f, 1.0f },
        { 0.0f, 0.0f, 1.0f },
        { 0.0f, 0.0f, 1.0f },
        { 0.0f, 0.0f, 1.0f }
    };
    const std::vector<nifly::Color4> colors(4, nifly::Color4(1.0f, 1.0f, 1.0f, 1.0f));

    int count = 0;
    for (const auto& school : schools) {
        for (const auto& layer : layers) {
            for (const auto& style : styles) {
                for (const auto& variant : variants) {
                    const std::string suffix = layer + style + variant;
                    nifly::NifFile nif;
                    nif.Create(nifly::NiVersion::getSSE());

                    auto* shape = nif.CreateShapeFromData("RuneQuad", &verts, &tris, &uvs, &norms);
                    if (!shape) {
                        std::cerr << "Failed to create shape for " << school << "_" << suffix << "\n";
                        return 1;
                    }
                    nif.SetColorsForShape(shape, colors);

                    auto shader = std::make_unique<nifly::BSEffectShaderProperty>();
                    shader->sourceTexture.get() = "textures\\ArcaneRunes\\rune_" + school + "_" + suffix + ".dds";
                    shader->textureClampMode = nifly::TexClampMode::CLAMP_S_CLAMP_T;
                    shader->shaderFlags1 = nifly::SLSF1_ZBUFFER_TEST | nifly::SLSF1_VERTEX_ALPHA;
                    shader->shaderFlags2 = nifly::SLSF2_DOUBLE_SIDED | nifly::SLSF2_VERTEX_COLORS;
                    shader->baseColor = nifly::Color4(1.0f, 1.0f, 1.0f, 1.0f);
                    shader->baseColorScale = 2.0f;
                    shader->falloffStartAngle = 1.0f;
                    shader->falloffStopAngle = 1.0f;
                    shader->falloffStartOpacity = 1.0f;
                    shader->falloffStopOpacity = 1.0f;

                    // Remove default BSLightingShaderProperty and attach BSEffectShaderProperty
                    nif.DeleteShader(shape);
                    int shaderID = nif.GetHeader().AddBlock(std::move(shader));
                    shape->ShaderPropertyRef()->index = shaderID;

                    auto alpha = std::make_unique<nifly::NiAlphaProperty>();
                    alpha->flags = 4844; // Alpha Blend: SrcAlpha / InvSrcAlpha
                    alpha->threshold = 0;
                    nif.AssignAlphaProperty(shape, std::move(alpha));

                    fs::path outPath = outDir / ("rune_" + school + "_" + suffix + ".nif");
                    nifly::NifSaveOptions opts;
                    opts.optimize = true;
                    opts.sortBlocks = true;
                    if (nif.Save(outPath, opts) != 0) {
                        std::cerr << "Failed to save " << outPath << "\n";
                        return 1;
                    }
                    ++count;
                }
            }
        }
    }

    // Generate 24 billboard particle quads (12 schools x colored + _tint)
    const float pr = 1.8f;
    const std::vector<nifly::Vector3> pVerts = {
        { -pr, -pr, 0.0f },
        {  pr, -pr, 0.0f },
        {  pr,  pr, 0.0f },
        { -pr,  pr, 0.0f }
    };
    for (const auto& school : schools) {
        for (const auto& variant : variants) {
            nifly::NifFile nif;
            nif.Create(nifly::NiVersion::getSSE());

            auto* shape = nif.CreateShapeFromData("RuneParticleQuad", &pVerts, &tris, &uvs, &norms);
            if (!shape) {
                std::cerr << "Failed to create particle shape for " << school << variant << "\n";
                return 1;
            }
            nif.SetColorsForShape(shape, colors);

            auto shader = std::make_unique<nifly::BSEffectShaderProperty>();
            shader->sourceTexture.get() = "textures\\ArcaneRunes\\particle_" + school + variant + ".dds";
            shader->textureClampMode = nifly::TexClampMode::CLAMP_S_CLAMP_T;
            shader->shaderFlags1 = nifly::SLSF1_ZBUFFER_TEST | nifly::SLSF1_VERTEX_ALPHA;
            shader->shaderFlags2 = nifly::SLSF2_DOUBLE_SIDED | nifly::SLSF2_VERTEX_COLORS;
            shader->baseColor = nifly::Color4(1.0f, 1.0f, 1.0f, 1.0f);
            shader->baseColorScale = 2.4f;
            shader->falloffStartAngle = 1.0f;
            shader->falloffStopAngle = 1.0f;
            shader->falloffStartOpacity = 1.0f;
            shader->falloffStopOpacity = 1.0f;

            nif.DeleteShader(shape);
            int shaderID = nif.GetHeader().AddBlock(std::move(shader));
            shape->ShaderPropertyRef()->index = shaderID;

            auto alpha = std::make_unique<nifly::NiAlphaProperty>();
            alpha->flags = 4844;
            alpha->threshold = 0;
            nif.AssignAlphaProperty(shape, std::move(alpha));

            fs::path outPath = outDir / ("particle_" + school + variant + ".nif");
            nifly::NifSaveOptions opts;
            opts.optimize = true;
            opts.sortBlocks = true;
            if (nif.Save(outPath, opts) != 0) {
                std::cerr << "Failed to save " << outPath << "\n";
                return 1;
            }
            ++count;
        }
    }

    std::cout << "Generated " << count << " Skyrim SE NIF files in " << outDir.string() << "\n";
    return 0;
}
