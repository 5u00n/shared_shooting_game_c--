#version 330

in vec3 fragPosition;
in vec3 fragNormal;
in vec2 fragTexCoord;

uniform sampler2D texture0;     // Diffuse/Albedo
uniform sampler2D texture1;     // Normal Map
uniform sampler2D texture2;     // Roughness Map
uniform sampler2D texture3;     // Metallic Map

uniform vec3 viewPos;
uniform vec3 lightPos;
uniform vec3 lightColor;
uniform float lightIntensity;

out vec4 finalColor;

const float PI = 3.14159265359;

// Normal mapping
vec3 getNormalFromMap(vec3 normal, vec3 tangent, vec3 bitangent)
{
    vec3 normalMap = texture(texture1, fragTexCoord).rgb;
    normalMap = normalMap * 2.0 - 1.0;
    
    vec3 norm = normalize(normal);
    tangent = normalize(tangent - dot(tangent, norm) * norm);
    bitangent = cross(norm, tangent);
    
    mat3 TBN = mat3(tangent, bitangent, norm);
    return normalize(TBN * normalMap);
}

// Fresnel-Schlick approximation
vec3 fresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

// GGX distribution
float distributionGGX(vec3 N, vec3 H, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;
    
    float nom   = a2;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;
    
    return nom / denom;
}

// Geometry function (Schlick-GGX)
float geometrySchlickGGX(float NdotV, float roughness)
{
    float r = (roughness + 1.0);
    float k = (r * r) / 8.0;

    float nom   = NdotV;
    float denom = NdotV * (1.0 - k) + k;
    
    return nom / denom;
}

float geometrySmith(vec3 N, vec3 V, vec3 L, float roughness)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx2  = geometrySchlickGGX(NdotV, roughness);
    float ggx1  = geometrySchlickGGX(NdotL, roughness);
    
    return ggx1 * ggx2;
}

void main()
{
    // Textures
    vec3 albedo = texture(texture0, fragTexCoord).rgb;
    float roughness = texture(texture2, fragTexCoord).r;
    float metallic = texture(texture3, fragTexCoord).r;
    
    vec3 N = normalize(fragNormal);
    vec3 V = normalize(viewPos - fragPosition);
    
    vec3 F0 = vec3(0.04);
    F0 = mix(F0, albedo, metallic);
    
    vec3 Lo = vec3(0.0);
    
    // Main light
    vec3 L = normalize(lightPos - fragPosition);
    vec3 H = normalize(V + L);
    float distance    = length(lightPos - fragPosition);
    float attenuation = 1.0 / (distance * distance);
    vec3 radiance     = lightColor * attenuation * lightIntensity;
    
    float NDF = distributionGGX(N, H, roughness);
    float G   = geometrySmith(N, V, L, roughness);
    vec3  F   = fresnelSchlick(max(dot(H, V), 0.0), F0);
    
    vec3 kS = F;
    vec3 kD = vec3(1.0) - kS;
    kD *= 1.0 - metallic;
    
    vec3 numerator    = NDF * G * F;
    float denominator = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0)  + 0.0001;
    vec3 specular     = numerator / denominator;
    
    float NdotL = max(dot(N, L), 0.0);
    Lo += (kD * albedo / PI + specular) * radiance * NdotL;
    
    // Ambient
    vec3 ambient = vec3(0.03) * albedo;
    vec3 color = ambient + Lo;
    
    // HDR tonemapping + Gamma correction
    color = color / (color + vec3(1.0));
    color = pow(color, vec3(1.0/2.2));
    
    finalColor = vec4(color, 1.0);
}
