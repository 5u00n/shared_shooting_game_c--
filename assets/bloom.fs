#version 330

in vec2 fragTexCoord;

uniform sampler2D texture0;
uniform float bloomThreshold;
uniform float bloomIntensity;

out vec4 finalColor;

void main()
{
    vec4 texColor = texture(texture0, fragTexCoord);
    float brightness = dot(texColor.rgb, vec3(0.299, 0.587, 0.114));
    
    if(brightness > bloomThreshold)
    {
        vec3 glowColor = texColor.rgb * bloomIntensity;
        finalColor = vec4(glowColor, texColor.a);
    }
    else
    {
        finalColor = texColor;
    }
}
