#ifndef RENDERER_H
#define RENDERER_H

#include "raylib.h"
#include <vector>

struct Material {
  Texture2D albedo;
  Texture2D normal;
  Texture2D roughness;
  Texture2D metallic;
  float roughnessValue;
  float metallicValue;
  bool isLoaded;
};

struct PointLight {
  Vector3 position;
  Vector3 color;
  float intensity;
  float radius;
};

struct Glow {
  Vector3 position;
  Color color;
  float intensity;
  float radius;
};

class AdvancedRenderer {
public:
  AdvancedRenderer();
  ~AdvancedRenderer();

  void Init();
  void Shutdown();

  Material CreateMaterial(const char *albedoPath, const char *normalPath,
                          const char *roughnessPath, const char *metallicPath,
                          float roughness, float metallic);

  void LoadDefaultMaterials();

  void AddPointLight(Vector3 pos, Vector3 color, float intensity,
                     float radius);
  void AddGlow(Vector3 pos, Color color, float intensity, float radius);

  void BeginLighting();
  void EndLighting();

  void DrawCubeWithMaterial(Vector3 position, Vector3 size, Color color,
                            Material &mat);
  void DrawSphereWithMaterial(Vector3 position, float radius, Color color,
                              Material &mat);

  void ApplyBloomEffect();
  void ApplyPostProcessing();

  Shader GetPBRShader() const { return pbrShader; }
  Shader GetBloomShader() const { return bloomShader; }

private:
  std::vector<PointLight> pointLights;
  std::vector<Glow> glows;

  Shader pbrShader;
  Shader bloomShader;
  Shader postProcessShader;

  Material defaultMaterial;
  Material neonMaterial;
  Material metallicMaterial;

  RenderTexture2D bloomTexture;
  bool bloomEnabled;
};

#endif
