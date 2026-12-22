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
            float green = smoothstep(0.035, 0.17, c.g - max(c.r, c.b));
            float cyan = smoothstep(0.08, 0.32, min(c.g,c.b) - c.r)
                       * smoothstep(0.42, 0.78, c.g);
            float light = dot(c, vec3(0.25, 0.65, 0.10));
            vec3 purple = mix(vec3(0.065,0.046,0.10), vec3(0.33,0.255,0.435), light);
            vec3 gold = mix(vec3(0.89,0.40,0.01), vec3(1.0,0.97,0.22), light);
            #ifdef FRAME
                float pink = smoothstep(0.1, 0.32, min(c.r,c.b) - c.g);
                c = mix(c, purple, max(green, pink));
                c = mix(c, gold, cyan);
            #elif defined(TITLE)
                c = mix(c, gold, green);
            #else
                c = mix(c, purple * 0.68, green);
            #endif
            gl_FragColor = tintColor * vec4(c * texel.a, texel.a);
        }
    )glsl";

    enum class Skin { Button, Frame, Title };

    inline cocos2d::CCGLProgram* palette(Skin skin) {
        using namespace cocos2d;
        auto cache = CCShaderCache::sharedShaderCache();
        auto key = skin == Skin::Frame ? "omgrod.geodify/frame" :
                   skin == Skin::Title ? "omgrod.geodify/title" : "omgrod.geodify/button";
        if (auto cached = cache->programForKey(key)) return cached;

        std::string source = skin == Skin::Frame ? "#define FRAME\n" :
                             skin == Skin::Title ? "#define TITLE\n" : "";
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
