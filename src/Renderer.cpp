#include "Renderer.h"
#include <cstring>

AdvancedRenderer::AdvancedRenderer() : bloomEnabled(true) {
  std::memset(&pbrShader, 0, sizeof(Shader));
  std::memset(&bloomShader, 0, sizeof(Shader));
  std::memset(&postProcessShader, 0, sizeof(Shader));
  std::memset(&bloomTexture, 0, sizeof(RenderTexture2D));
}

AdvancedRenderer::~AdvancedRenderer() { Shutdown(); }

void AdvancedRenderer::Init() {
  // Load shaders
  pbrShader = LoadShader("assets/pbr.vs", "assets/pbr.fs");
  bloomShader = LoadShader(0, "assets/bloom.fs");

  // Create render texture for bloom effect
  bloomTexture = LoadRenderTexture(GetScreenWidth(), GetScreenHeight());

  LoadDefaultMaterials();
}

void AdvancedRenderer::LoadDefaultMaterials() {
  // Create simple white albedo
  Image whiteImg = GenImageColor(256, 256, WHITE);
  defaultMaterial.albedo = LoadTextureFromImage(whiteImg);
  UnloadImage(whiteImg);

  // Create default normal map (neutral blue)
  Image normalImg = GenImageColor(256, 256, (Color){128, 128, 255, 255});
  defaultMaterial.normal = LoadTextureFromImage(normalImg);
  UnloadImage(normalImg);

  // Create roughness map
  Image roughImg = GenImageColor(256, 256, (Color){128, 128, 128, 255});
  defaultMaterial.roughness = LoadTextureFromImage(roughImg);
  UnloadImage(roughImg);

  // Create metallic map
  Image metalImg = GenImageColor(256, 256, BLACK);
  defaultMaterial.metallic = LoadTextureFromImage(metalImg);
  UnloadImage(metalImg);

  defaultMaterial.roughnessValue = 0.5f;
  defaultMaterial.metallicValue = 0.0f;
  defaultMaterial.isLoaded = true;

  // Create neon material (bright, high metallic)
  Image neonAlbedo =
      GenImageColor(256, 256, (Color){0, 255, 200, 255}); // Cyan
  neonMaterial.albedo = LoadTextureFromImage(neonAlbedo);
  UnloadImage(neonAlbedo);

  neonMaterial.normal = defaultMaterial.normal;
  neonMaterial.roughness = defaultMaterial.roughness;

  Image neonMetal = GenImageColor(256, 256, (Color){255, 255, 255, 255});
  neonMaterial.metallic = LoadTextureFromImage(neonMetal);
  UnloadImage(neonMetal);

  neonMaterial.roughnessValue = 0.2f;
  neonMaterial.metallicValue = 0.9f;
  neonMaterial.isLoaded = true;

  // Create metallic material
  Image metalAlbedo = GenImageColor(256, 256, (Color){150, 150, 150, 255});
  metallicMaterial.albedo = LoadTextureFromImage(metalAlbedo);
  UnloadImage(metalAlbedo);

  metallicMaterial.normal = defaultMaterial.normal;
  metallicMaterial.roughness = defaultMaterial.roughness;
  metallicMaterial.metallic = neonMaterial.metallic;
  metallicMaterial.roughnessValue = 0.3f;
  metallicMaterial.metallicValue = 0.7f;
  metallicMaterial.isLoaded = true;
}

Material AdvancedRenderer::CreateMaterial(const char *albedoPath,
                                          const char *normalPath,
                                          const char *roughnessPath,
                                          const char *metallicPath,
                                          float roughness, float metallic) {
  Material mat;
  mat.albedo = LoadTexture(albedoPath);
  mat.normal = LoadTexture(normalPath);
  mat.roughness = LoadTexture(roughnessPath);
  mat.metallic = LoadTexture(metallicPath);
  mat.roughnessValue = roughness;
  mat.metallicValue = metallic;
  mat.isLoaded = (mat.albedo.id > 0 && mat.normal.id > 0);
  return mat;
}

void AdvancedRenderer::AddPointLight(Vector3 pos, Vector3 color,
                                     float intensity, float radius) {
  PointLight light;
  light.position = pos;
  light.color = color;
  light.intensity = intensity;
  light.radius = radius;
  pointLights.push_back(light);
}

void AdvancedRenderer::AddGlow(Vector3 pos, Color color, float intensity,
                               float radius) {
  Glow g;
  g.position = pos;
  g.color = color;
  g.intensity = intensity;
  g.radius = radius;
  glows.push_back(g);
}

void AdvancedRenderer::BeginLighting() { pointLights.clear(); }

void AdvancedRenderer::EndLighting() {
  // Render all point lights as spheres with bloom
  for (const auto &light : pointLights) {
    float brightness = (light.intensity / 5.0f) * 255.0f;
    Color lightColor = (Color){(unsigned char)(light.color.x * brightness),
                              (unsigned char)(light.color.y * brightness),
                              (unsigned char)(light.color.z * brightness), 255};

    // Draw a glowing sphere
    DrawSphere(light.position, light.radius, lightColor);
  }
}

void AdvancedRenderer::DrawCubeWithMaterial(Vector3 position, Vector3 size,
                                            Color color, Material &mat) {
  DrawCube(position, size.x, size.y, size.z, color);
  // Future: Use mat for PBR rendering
}

void AdvancedRenderer::DrawSphereWithMaterial(Vector3 position, float radius,
                                              Color color, Material &mat) {
  DrawSphere(position, radius, color);
  // Future: Use mat for PBR rendering
}

void AdvancedRenderer::ApplyBloomEffect() {
  // Draw to bloom texture
  BeginTextureMode(bloomTexture);
  ClearBackground(BLANK);
  // Bloom composition would happen here
  EndTextureMode();
}

void AdvancedRenderer::ApplyPostProcessing() {
  // Apply post-processing effects
  // This is where we'd apply color grading, film grain, etc.
}

void AdvancedRenderer::Shutdown() {
  if (pbrShader.id > 0)
    UnloadShader(pbrShader);
  if (bloomShader.id > 0)
    UnloadShader(bloomShader);
  if (bloomTexture.id > 0)
    UnloadRenderTexture(bloomTexture);
}
