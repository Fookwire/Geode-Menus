#pragma once

#include <Geode/Geode.hpp>
#include <Geode/cocos/shaders/CCShaderCache.h>

namespace menuTheme {
    // Match Cocos' sprite attributes and built-in uniforms. Only the sampled
    // texture changes, so fades, disabled states and press animations survive.
    constexpr auto vertex = R"glsl(
        attribute vec4 a_position;
        attribute vec2 a_texCoord;
        attribute vec4 a_color;
        #ifdef GL_ES
        varying lowp vec4 tintColor;
        varying mediump vec2 uv;
        #else
        varying vec4 tintColor;
        varying vec2 uv;
        #endif
        void main() {
            gl_Position = CC_MVPMatrix * a_position;
            tintColor = a_color;
            uv = a_texCoord;
        }
    )glsl";

    constexpr auto fragment = R"glsl(
        #ifdef GL_ES
        precision mediump float;
        #endif
        uniform sampler2D CC_Texture0;
        #ifdef GL_ES
        varying lowp vec4 tintColor;
        varying mediump vec2 uv;
        #else
        varying vec4 tintColor;
        varying vec2 uv;
        #endif
        void main() {
            vec4 texel = texture2D(CC_Texture0, uv);
            vec3 c = texel.rgb / max(texel.a, 0.001);
            // A relative mask covers shaded edges as well as saturated lime.
            // Keep neutral lettering, black outlines and transparent edges intact.
            float green = smoothstep(0.03, 0.095, c.g - max(c.r, c.b));
            float light = dot(c, vec3(0.25, 0.65, 0.10));
            vec3 violet = mix(vec3(0.075,0.055,0.12), vec3(0.35,0.27,0.47), light);
            vec3 gold = mix(vec3(0.88,0.36,0.01), vec3(1.0,0.96,0.28), light);
            #ifdef FRAME
                float cyan = smoothstep(0.02, 0.12, min(c.g,c.b) - c.r) * smoothstep(0.54, 0.76, c.g / max(c.b, 0.001));
                float pink = smoothstep(0.07, 0.18, min(c.r,c.b) - c.g);
                c = mix(c, violet, max(green, pink));
                c = mix(c, gold, cyan);
            #elif defined(TITLE)
                c = mix(c, gold, green);
            #elif defined(SURFACE) || defined(TAB)
                // Only used on isolated backgrounds, never on icon artwork.
                float chroma = max(max(c.r,c.g),c.b) - min(min(c.r,c.g),c.b);
                vec3 base = mix(vec3(0.075,0.065,0.11), vec3(0.255,0.215,0.305), light);
                #ifdef TAB
                    base = mix(base, vec3(0.40,0.34,0.46) * (0.75 + light * 0.4), green);
                #endif
                c = mix(c, base, smoothstep(0.01, 0.07, chroma));
            #else
                c = mix(c, violet * 0.66, green);
            #endif
            gl_FragColor = tintColor * vec4(c * texel.a, texel.a);
        }
    )glsl";

    enum class Skin { Button, Frame, Title, Surface, Tab };

    inline cocos2d::CCGLProgram* palette(Skin skin) {
        using namespace cocos2d;
        auto cache = CCShaderCache::sharedShaderCache();
        struct Variant { char const* key; char const* define; };
        static constexpr Variant variants[] = {
            {"omgrod.geodify/button", ""},
            {"omgrod.geodify/frame", "#define FRAME\n"},
            {"omgrod.geodify/title", "#define TITLE\n"},
            {"omgrod.geodify/surface", "#define SURFACE\n"},
            {"omgrod.geodify/tab", "#define TAB\n"},
        };
        auto [key, define] = variants[static_cast<unsigned>(skin)];
        if (auto cached = cache->programForKey(key)) return cached;
        std::string source = define;
        source += fragment;
        auto program = new CCGLProgram();
        program->autorelease();
        if (!program->initWithVertexShaderByteArray(vertex, source.c_str())) return nullptr;
        program->addAttribute(kCCAttributeNamePosition, kCCVertexAttrib_Position);
        program->addAttribute(kCCAttributeNameColor, kCCVertexAttrib_Color);
        program->addAttribute(kCCAttributeNameTexCoord, kCCVertexAttrib_TexCoords);
        if (!program->link()) return nullptr;
        program->updateUniforms();
        cache->addProgram(program, key);
        return program;
    }
}
