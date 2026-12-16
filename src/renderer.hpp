#pragma once
#import <MetalKit/MetalKit.h>
#import <CoreText/CoreText.h>
#include <unordered_map>
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>
#include <stdexcept>
using std::clamp;
using std::max;
using std::min;
using std::string;
using std::vector;
inline NSString *ns(const string &s) {
    return [NSString stringWithUTF8String:s.c_str()];
}
struct Area {
    float x = 0, y = 0, w = 1, h = 1;
    bool contains(float a, float b) const { return a >= x && a < x + w && b >= y && b < y + h; }
};
struct Color {
    float r, g, b, a;
    Color(unsigned rgb = 0xffffff, float alpha = 1)
        : r((rgb >> 16) / 255.f), g(((rgb >> 8) & 255) / 255.f), b((rgb & 255) / 255.f), a(alpha) {}
};
struct Pt {
    float x, y;
};
struct Vertex {
    Pt pos, uv;
    Color color;
    float mode, time;
};
struct Glyph {
    Area uv;
    float w, h;
};
struct Batch {
    int tex, start, count;
};
struct Renderer {
    id<MTLDevice> device;
    id<MTLCommandQueue> queue;
    id<MTLRenderPipelineState> pipeline;
    vector<id<MTLTexture>> textures;
    vector<Vertex> v;
    vector<Batch> batches;
    std::unordered_map<string, Glyph> glyphs;
    static constexpr int atlas = 4096;
    int ax = 0, ay = 0, lineH = 0;
    float time = 0;
    id<MTLTexture> makeTexture(int w, int h, MTLPixelFormat fmt = MTLPixelFormatRGBA8Unorm) {
        auto desc =
            [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:fmt width:w height:h mipmapped:NO];
        desc.usage = MTLTextureUsageShaderRead | MTLTextureUsageRenderTarget;
        desc.storageMode = MTLStorageModeShared;
        return [device newTextureWithDescriptor:desc];
    }
    enum Tex {
        Text,
        City,
        Forest,
        Alps,
        Cars,
        Faces,
        Walk,
        Cover,
        Inside,
        Trees,
        Station,
        Survivors = Station + 6
    };
    Renderer(id<MTLDevice> d, const string &dir) : device(d) {
        queue = [device newCommandQueue];
        NSString *source = @R"shader(
#include <metal_stdlib>
using namespace metal;
struct V { packed_float2 p,uv; packed_float4 color; float mode,t; };
struct O { float4 p [[position]];float2 uv;float4 c;float mode,t; };
vertex O project(const device V* data [[buffer(0)]],uint id [[vertex_id]]){
 V v=data[id]; O o;
 o.p=float4(v.p.x/720.-1.,1.-v.p.y/450.,0,1);o.uv=v.uv;o.c=v.color;o.mode=v.mode;o.t=v.t;return o;
}
float hash21(float2 p){float3 a=fract(p.xyx*.1031);a+=dot(a,a.yzx+33.33);return fract((a.x+a.y)*a.z);}
float noise(float2 p){
 float2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);
 return mix(mix(hash21(i),hash21(i+float2(1,0)),f.x),mix(hash21(i+float2(0,1)),hash21(i+1.),f.x),f.y);
}
fragment float4 colorize(O i [[stage_in]],texture2d<float> img [[texture(0)]]){
 constexpr sampler s(filter::linear,address::clamp_to_edge);
 float4 c=float4(i.c.rgb*i.c.a,i.c.a);
 if(i.mode<.5)return c;
 if(i.mode<1.5)return img.sample(s,i.uv)*c;
 if(i.mode<2.5)return c*pow(max(0.,1.-length(i.uv*2.-1.)),2.2);
 if(i.mode<3.5){
   float2 p=i.uv*float2(5.,3.)-float2(i.t*.085,i.t*.013);
   float a=noise(p)*.53+noise(p*2.1)*.28+noise(p*4.2)*.13+noise(p*8.)*.06;
   return c*smoothstep(.0,.26,i.uv.y)*(1.-smoothstep(.76,1.,i.uv.y))*a;
 }
 if(i.mode<4.5)return c*smoothstep(0.,1.,i.uv.y);
 if(i.mode<5.5)return c*smoothstep(0.,1.,i.uv.x);
 if(i.mode<6.5)return c*hash21(floor(i.p.xy)+floor(i.t*12.));
 if(i.mode<7.5){
  float2 q=(i.uv-.5)*float2(1.,1.18);
  return c*smoothstep(.32,.81,length(q));
 }
 float2 q=i.uv*2.-1.;
 float radius=length(q);
 return c*(1.-smoothstep(.92,1.,radius));
}
)shader";
        NSError *err = nil;
        id<MTLLibrary> l = [d newLibraryWithSource:source options:nil error:&err];
        if (!l)
            throw std::runtime_error(err.localizedDescription.UTF8String);
        MTLRenderPipelineDescriptor *p = [MTLRenderPipelineDescriptor new];
        p.vertexFunction = [l newFunctionWithName:@"project"];
        p.fragmentFunction = [l newFunctionWithName:@"colorize"];
        auto a = p.colorAttachments[0];
        a.pixelFormat = MTLPixelFormatBGRA8Unorm;
        a.blendingEnabled = YES;
        a.sourceRGBBlendFactor = MTLBlendFactorOne;
        a.sourceAlphaBlendFactor = MTLBlendFactorOne;
        a.destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
        a.destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
        pipeline = [d newRenderPipelineStateWithDescriptor:p error:&err];
        if (!pipeline)
            throw std::runtime_error(err.localizedDescription.UTF8String);
        textures.push_back(makeTexture(atlas, atlas));
        for (string name :
             {"city", "forest", "mountain", "rolling", "crew", "walk", "cover", "inside", "trees",
              "station", "clinic", "depot", "school", "works", "bridge", "survivors"}) {
            NSURL *url = [NSURL fileURLWithPath:ns(dir + "/" + name + ".png")];
            CGImageSourceRef src = CGImageSourceCreateWithURL((__bridge CFURLRef)url, nullptr);
            if (!src)
                throw std::runtime_error("Missing image: " + name);
            CGImageRef cg = CGImageSourceCreateImageAtIndex(src, 0, nullptr);
            int w = CGImageGetWidth(cg), h = CGImageGetHeight(cg);
            vector<unsigned char> buf(w * h * 4);
            auto cs = CGColorSpaceCreateDeviceRGB();
            auto ctx =
                CGBitmapContextCreate(buf.data(), w, h, 8, w * 4, cs, kCGImageAlphaPremultipliedLast);
            CGContextDrawImage(ctx, CGRectMake(0, 0, w, h), cg);
            auto tex = makeTexture(w, h);
            [tex replaceRegion:MTLRegionMake2D(0, 0, w, h)
                   mipmapLevel:0
                     withBytes:buf.data()
                   bytesPerRow:w * 4];
            textures.push_back(tex);
            CGContextRelease(ctx);
            CGColorSpaceRelease(cs);
            CGImageRelease(cg);
            CFRelease(src);
        }
    }
    void begin(float t) {
        time = t;
        v.clear();
        batches.clear();
        if (ay > atlas - 440) {
            glyphs.clear();
            ax = ay = lineH = 0;
            textures[0] = makeTexture(atlas, atlas);
        }
    }
    void quad(Pt a, Pt b, Pt c, Pt d, Color col, int tex = 0, float mode = 0, Area uv = {}) {
        if (batches.empty() || batches.back().tex != tex)
            batches.push_back({tex, (int)v.size(), 0});
        batches.back().count += 6;
        auto put = [&](Pt p, float u, float w) {
            v.push_back({p, {uv.x + u * uv.w, uv.y + w * uv.h}, col, mode, time});
        };
        put(a, 0, 0);
        put(b, 1, 0);
        put(c, 1, 1);
        put(a, 0, 0);
        put(c, 1, 1);
        put(d, 0, 1);
    }
    void rect(float x, float y, float w, float h, Color col, int mode = 0, int tex = 0, Area uv = {}) {
        quad({x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}, col, tex, mode, uv);
    }
    void sprite(int tex, Area r, Area uv = {}, Color col = {}) {
        rect(r.x, r.y, r.w, r.h, col, 1, tex, uv);
    }
    void line(float x, float y, float x2, float y2, float width, Color col) {
        float l = max(.001f, hypotf(x2 - x, y2 - y)), dx = (y2 - y) * .5f * width / l,
              dy = (x - x2) * .5f * width / l;
        quad({x - dx, y - dy}, {x + dx, y + dy}, {x2 + dx, y2 + dy}, {x2 - dx, y2 - dy}, col);
    }
    void glow(float x, float y, float w, float h, Color c) { rect(x - w * .5f, y - h * .5f, w, h, c, 2); }
    void box(Area r, Color c, float t = 1) {
        rect(r.x, r.y, r.w, t, c);
        rect(r.x, r.y + r.h - t, r.w, t, c);
        rect(r.x, r.y, t, r.h, c);
        rect(r.x + r.w - t, r.y, t, r.h, c);
    }
    Glyph glyph(const string &str, int size, int style) {
        string key = std::to_string(size) + "." + std::to_string(style) + str;
        if (auto it = glyphs.find(key); it != glyphs.end())
            return it->second;
        NSString *name = style == 2   ? @"Songti SC Bold"
                         : style == 3 ? @"Menlo-Bold"
                         : style == 1 ? @"PingFangSC-Semibold"
                                      : @"PingFangSC-Regular";
        auto ft = CTFontCreateWithName((__bridge CFStringRef)name, size, nullptr);
        auto attr = [[NSAttributedString alloc]
            initWithString:ns(str)
                attributes:@{
                    (__bridge NSString *)kCTFontAttributeName : (__bridge id)ft,
                    (__bridge NSString *)kCTForegroundColorFromContextAttributeName : @YES
                }];
        auto l = CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)attr);
        CGFloat asc, desc;
        float advance = CTLineGetTypographicBounds(l, &asc, &desc, nullptr);
        int w = std::min(atlas, int(ceil(advance)) + 8), h = int(ceil(asc + desc)) + 8;
        if (ax + w > atlas) {
            ax = 0;
            ay += lineH;
            lineH = 0;
        }
        if (ay + h > atlas) {
            CFRelease(l);
            CFRelease(ft);
            return {{}, 0, 0};
        }
        vector<unsigned char> buf(w * h * 4);
        auto cs = CGColorSpaceCreateDeviceRGB();
        auto ctx = CGBitmapContextCreate(buf.data(), w, h, 8, w * 4, cs, kCGImageAlphaPremultipliedLast);
        CGContextSetRGBFillColor(ctx, 1, 1, 1, 1);
        CGContextSetTextPosition(ctx, 4, 4 + ceil(desc));
        CTLineDraw(l, ctx);
        [textures[0] replaceRegion:MTLRegionMake2D(ax, ay, w, h)
                       mipmapLevel:0
                         withBytes:buf.data()
                       bytesPerRow:w * 4];
        CGContextRelease(ctx);
        CGColorSpaceRelease(cs);
        CFRelease(l);
        CFRelease(ft);
        Glyph g = {
            {ax / float(atlas), ay / float(atlas), w / float(atlas), h / float(atlas)}, float(w), float(h)};
        ax += w;
        lineH = max(lineH, h);
        glyphs.emplace(key, g);
        return g;
    }
    // Text anchors use the optical vertical centre.
    void label(const string &s, float x, float y, int px, Color col, int style = 0, float align = 0,
               float limit = 2000) {
        if (s.empty())
            return;
        auto g = glyph(s, px, style);
        float k = min(1.f, limit / max(1.f, g.w - 8));
        sprite(0, {roundf(x - 4 * k - align * (g.w - 8) * k), roundf(y - g.h * k / 2), g.w * k, g.h * k},
               g.uv, col);
    }
    void submit(id<MTLTexture> target, id<CAMetalDrawable> drawable = nil) {
        auto pass = [MTLRenderPassDescriptor renderPassDescriptor];
        auto c = pass.colorAttachments[0];
        c.texture = target;
        c.loadAction = MTLLoadActionClear;
        c.storeAction = MTLStoreActionStore;
        c.clearColor = MTLClearColorMake(.018, .025, .03, 1);
        auto cb = [queue commandBuffer];
        auto enc = [cb renderCommandEncoderWithDescriptor:pass];
        double scale = std::min(target.width / 1440., target.height / 900.);
        MTLViewport vp = {(target.width - scale * 1440) * .5,
                          (target.height - scale * 900) * .5,
                          1440 * scale,
                          900 * scale,
                          0,
                          1};
        [enc setViewport:vp];
        [enc setRenderPipelineState:pipeline];
        auto buffer = [device newBufferWithBytes:v.data()
                                          length:v.size() * sizeof(Vertex)
                                         options:MTLResourceStorageModeShared];
        [enc setVertexBuffer:buffer offset:0 atIndex:0];
        for (auto b : batches) {
            [enc setFragmentTexture:textures[b.tex] atIndex:0];
            [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:b.start vertexCount:b.count];
        }
        [enc endEncoding];
        if (drawable)
            [cb presentDrawable:drawable];
        [cb commit];
        if (!drawable)
            [cb waitUntilCompleted];
    }
    void snapshot(const string &path) {
        int w = 1440, h = 900;
        auto tex = makeTexture(w, h, MTLPixelFormatBGRA8Unorm);
        submit(tex);
        auto b = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nil
                                                         pixelsWide:w
                                                         pixelsHigh:h
                                                      bitsPerSample:8
                                                    samplesPerPixel:4
                                                           hasAlpha:YES
                                                           isPlanar:NO
                                                     colorSpaceName:NSDeviceRGBColorSpace
                                                        bytesPerRow:w * 4
                                                       bitsPerPixel:32];
        [tex getBytes:b.bitmapData bytesPerRow:w * 4 fromRegion:MTLRegionMake2D(0, 0, w, h) mipmapLevel:0];
        auto ptr = b.bitmapData;
        for (int i = 0; i < w * h * 4; i += 4)
            std::swap(ptr[i], ptr[i + 2]);
        [[b representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:ns(path)
                                                                              atomically:YES];
    }
};
