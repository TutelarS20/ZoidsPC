// Fireball adapted from "Explosion Fireball on One Sphere for Godot 4"
// Copyright (c) 2026 gennai (https://gennai.itch.io)
// MIT License
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

// Build a rising cluster in world space. Each lobe contributes a squared
// chord length. The closest surface gives both the contour and its depth.
float flameFront(vec2 xy, mat3 toView, float age, float seed) {
    float lift = smoothstep(0.05,1.12,age);
    float spread = 0.73+0.37*smoothstep(0.0,0.55,age);
    float side = seed > 8.5 ? -1.0 : 1.0;
    const vec4 lobes[7] = vec4[7](
        vec4( 0.00, 0.00, 0.00,0.69),
        vec4(-0.58, 0.12, 0.21,0.47),
        vec4( 0.49, 0.30,-0.28,0.53),
        vec4(-0.21, 0.65,-0.15,0.45),
        vec4( 0.62,-0.27, 0.26,0.36),
        vec4(-0.36,-0.31,-0.40,0.40),
        vec4( 0.10, 0.35, 0.57,0.39));
    float front = -2.0;
    for (int k=0;k<7;++k) {
        vec4 lobe = lobes[k];
        vec3 center = lobe.xyz*spread;
        center.x *= side;
        center.y += lift*(0.28+0.43*lobe.y);
        vec3 offset = toView*center;
        vec2 d = xy-offset.xy;
        float chord = lobe.w*lobe.w-dot(d,d);
        float z = sqrt(max(0.0,chord))+offset.z*0.32;
        // Blend only across a narrow boundary so the lobes stay distinct.
        front = max(front, min(z, chord*4.0+0.16));
    }
    return front;
}

vec4 fireball(vec2 xy, mat3 toView, float radius, float age, float seed, float gap) {
    float t = age / 1.25;
    vec3 drift = vec3(seed,seed-age*1.9,seed);
    vec3 plane = transpose(toView)*vec3(xy,0.0);
    vec2 warp = vec2(value_noise(plane*3.1+drift),value_noise(plane*4.2+drift+5.7))-0.5;
    float front = flameFront(xy+warp*0.27,toView,age,seed);
    if (front < -0.31) return vec4(0.0);
    vec3 local = vec3(xy,max(0.0,front));
    vec3 p = transpose(toView)*vec3(xy,local.z*0.48)*5.3+drift;
    float n = fog_fbm(p);
    float detail = value_noise(p*3.6+drift);
    float field = mix(n,detail,0.31);
    float edge = smoothstep(-0.23,0.53,front+(field-0.5)*0.68);
    edge *= smoothstep(-0.31,0.0,front);
    float depthGap = gap+front*radius;
    float alive = smoothstep(0.0,0.24,field+0.04-0.91*smoothstep(0.36,1.0,t));
    float heat = clamp(0.93-t+(field-0.5)*1.32+0.1*local.z,0.0,1.0);
    vec3 soot = vec3(0.10,0.095,0.093)*(0.55+n);
    vec3 rgb = mix(soot,vec3(0.79,0.085,0.014),smoothstep(0.14,0.47,heat));
    rgb = mix(rgb,vec3(1.1,0.44,0.045),smoothstep(0.46,0.78,heat));
    rgb = mix(rgb,vec3(1.2,1.03,0.76),smoothstep(0.78,1.0,heat));
    // Dark caps cool first, leaving narrow incandescent seams between them.
    float cool = smoothstep(0.08,0.36,t);
    float ridge = n+0.11*(detail-0.5);
    float cap = smoothstep(0.49,0.60,ridge)*cool;
    float seam = 1.0-smoothstep(0.014,0.070,abs(ridge-0.49));
    rgb = mix(rgb,soot*(0.58+0.64*front),cap);
    rgb += vec3(1.35,0.66,0.17)*seam*cool*(1.0-smoothstep(0.40,0.76,t));
    float opacity = edge*alive*smoothstep(0.0,2.2,depthGap);
    opacity *= smoothstep(0.0,0.05,age)*(1.0-smoothstep(0.82,1.0,t));
    return vec4(rgb,opacity*mix(0.46,0.94,heat));
}

void compositeBlast(inout vec4 fire, vec4 layer) {
    fire.rgb = mix(fire.rgb,layer.rgb,layer.a);
    fire.a += layer.a*(1.0-fire.a);
}

// Soft transitions between three lighting bands keep the smoke readable.
vec3 sootColor(float noise, float light) {
    float shade = noise+light*0.12;
    float bands = 0.035+0.065*smoothstep(0.38,0.43,shade)
                       +0.105*smoothstep(0.57,0.63,shade);
    return vec3(0.037,0.033,0.032)+post.sun_color.rgb*bands;
}

// Camera-facing plumes, with a curved front for soft depth intersections.
void blastSmoke(inout vec4 fire, vec2 delta, mat3 toView, float age, float seed, float gap) {
    float density = smoothstep(0.10,0.62,age)*(1.0-smoothstep(1.0,2.95,age));
    if (density<=0.0 || gap < -22.0) return;
    float swell = 1.0-exp(-age*2.3);
    for (int i=0; i<3; ++i) {
        float k = float(i);
        float side = k-1.0;
        vec3 offset = toView*vec3(side*4.8*swell+age*1.3,age*3.6+(1.0-abs(side))*4.7*swell,side*1.8);
        float radius = (4.0+6.8*swell)*(1.0-abs(side)*0.23);
        vec2 p = (delta-offset.xy)/radius;
        float d2 = dot(p,p);
        if (d2>=1.0) continue;
        vec3 coord = vec3(p*3.2-vec2(0.0,age*0.74),age*0.56)+seed+k*9.1;
        float n = mix(fog_fbm(coord),value_noise(coord*4.1),0.24);
        float mask = 1.0-smoothstep(0.08,0.88,d2+(0.50-n)*1.25);
        float front = gap+offset.z+radius*0.42*sqrt(1.0-d2);
        mask *= smoothstep(0.0,mix(2.8,0.85,n),front)*(1.0-smoothstep(0.7,1.0,d2));
        vec3 soot = sootColor(n,dot(p,(toView*post.sun_dir.xyz).xy));
        float heat = smoothstep(0.42,0.80,n)*(1.0-smoothstep(0.28,1.05,age));
        compositeBlast(fire,vec4(soot+vec3(1.05,0.24,0.025)*heat,mask*density*0.88));
    }
}

// Evaluate only the streak in the current angular sector.
vec3 blastSparks(vec2 delta, mat3 toView, float age, float seed, float gap) {
    vec2 q = delta-(toView*vec3(0.0,age*(6.0-10.0*age),0.0)).xy;
    float r = length(q);
    if (r<0.2 || r>26.0) return vec3(0);
    float sector = (atan(q.y,q.x)+3.141593)*4.456338;
    vec3 h = fract(vec3(0.618,0.374,0.839)*(floor(sector)+seed));
    h = fract((h.yzx+0.37)*h*17.29);
    float lateral = abs(fract(sector)-0.2-0.6*h.x)*r*0.2244;
    float travel = (9.0+15.0*h.y)*(1.0-exp(-age*3.1));
    float along = max(0.0,abs(r-travel)-mix(0.04,0.76,h.z*h.z)*exp(-age*2.6));
    float falloff = dot(vec2(lateral,along),vec2(lateral,along));
    float fade = smoothstep(0.0,1.3,gap+3.0*h.z)*(1.0-smoothstep(0.34+h.x*0.4,1.25,age));
    fade *= 0.28+0.72*h.y;
    float tail = clamp((travel-r)/(2.0+4.0*h.z),0.0,1.0);
    float trail = exp(-55.0*lateral*lateral)*(1.0-tail)*smoothstep(0.0,0.06,tail);
    return fade*(vec3(1.4,0.77,0.26)*exp(-falloff*340.0)+vec3(0.39,0.10,0.012)*exp(-falloff*31.0)
                +vec3(0.96,0.32,0.075)*trail*(1.0-smoothstep(0.18,0.68,age)));
}

// A continuous column attached to the wreck. Project world up into the
// billboard and advect noise through it instead of looping whole sprites.
void wreckSmoke(inout vec4 fire, vec2 delta, mat3 toView, vec4 wreck, float gap) {
    vec3 up = toView[1];
    float height = dot(delta,up.xy)/max(0.32,dot(up.xy,up.xy));
    if (height < -3.0 || height > 25.0) return;
    float h = max(0.0,height);
    vec2 d = delta-up.xy*h;
    float radius = 3.5+0.32*h;
    if (dot(d,d)>4.0*radius*radius) return;
    // Let the plume rise out of the initial cloud, even when the death
    // animation moves the anchor a short distance away from the blast.
    float age = 2.0;
    for (int j=0; j<4; ++j) {
        vec4 b = post.blast[j];
        if (b.w <= 0.0) break;
        if (distance(b.xyz,wreck.xyz)<5.0) age = min(age,b.w);
    }
    float rise = smoothstep(0.0,0.45,age-height*0.049);
    if (rise<=0.0) return;
    float time = post.fog_time.x;
    d -= (toView*vec3(0.17*h,0.0,0.05*h)).xy;
    float side = dot(d,normalize(vec2(up.y,-up.x)+vec2(0.0001)));
    vec3 p = vec3(side*0.38,height*0.30-time*1.62,time*0.28)+wreck.w*3.7;
    float n = fog_fbm(p);
    d.x += radius*(n-0.5)*0.94;
    float r = length(d)/radius;
    float mask = 1.0-smoothstep(0.18,1.06,r+(0.5-n)*1.55);
    mask *= smoothstep(-3.0,0.6,height)*(1.0-smoothstep(10.0,25.0,h));
    mask *= smoothstep(0.0,2.0,gap+up.z*h+radius*(0.90-0.55*r));
    vec3 soot = sootColor(n,dot(d/radius,(toView*post.sun_dir.xyz).xy));
    compositeBlast(fire,vec4(soot,mask*0.84*rise));
}

// Single scattering from a finite light in a locally uniform medium.
// Integrate (1 - distance²/radius²)² over the visible ray chord. Depth clips
// the volume at the first opaque surface, including when the eye is inside.
float volumeLight(vec3 ray, float sceneZ, vec3 center, float radius) {
    float rayLength = length(ray);
    float t = dot(center, ray) / rayLength;
    float h2 = 1.0 - max(0.0, dot(center, center) - t*t) / (radius*radius);
    if (h2 <= 0.0) return 0.0;
    float h = sqrt(h2);
    vec2 x = clamp((vec2(0.0, sceneZ * rayLength) - t) / radius, -h, h);
    vec2 x2 = x*x;
    vec2 integral = x * (h2*h2 - (2.0/3.0)*h2*x2 + 0.2*x2*x2);
    return max(0.0, integral.y - integral.x) * exp(-0.0015 * max(0.0,t));
}

void blast_resolve(vec2 uv, inout vec2 sampleUV, out vec4 fire, out vec3 rim) {
    fire = vec4(0);
    rim = vec3(0);
    if (post.blast[0].w <= 0.0 && post.wrecks[0].w <= 0.0) return;
    vec2 size = vec2(textureSize(u_depth,0));
    vec2 scale = view_xy_per_texel(post.projection0,post.viewport0,post.viewport1);
    vec3 ray = view_ray(uv*size,post.projection0,post.projection1,post.viewport0,post.viewport1);
    vec3 eye = vec3(post.inv_view[0].w,post.inv_view[1].w,post.inv_view[2].w);
    mat3 toView = mat3(post.inv_view[0].xyz,post.inv_view[1].xyz,post.inv_view[2].xyz);
    float z = textureLod(u_depth,uv,0.0).r;
    float sceneZ = z>=1.0 ? 1e5 : linear_view_depth(z,post.projection1,post.viewport1);
    for (int i=0; i<16; ++i) {
        vec4 w = post.wrecks[i];
        if (w.w <= 0.0) break;
        vec3 center = toView*(w.xyz-eye);
        if (post.local_lights.x > 0.5 && center.z < 0.0) {
            float pulse = 0.85 + 0.15 * sin(post.fog_time.x * 9.0 + w.w);
            rim += vec3(0.19,0.062,0.014) * pulse * volumeLight(ray, sceneZ, center, 14.0);
        }
        if (center.z < -2.0)
            wreckSmoke(fire,-ray.xy*center.z-center.xy,toView,w,sceneZ+center.z);
    }
    for (int i=0; i<4; ++i) {
        vec4 b = post.blast[i];
        if (b.w <= 0.0) break;
        vec3 center = toView*(b.xyz-eye);
        float dist = -center.z;
        if (dist < 2.0) continue;
        vec2 delta = ray.xy*dist-center.xy;
        float r = length(delta);
        float t = min(1.0,b.w/0.58);
        float wave = 2.0+40.0*t*(1.5-0.5*t);
        float width = max(0.68+wave*0.053,abs(scale.y)*dist*1.6);
        float x = (r-wave)/width;
        if (t<1.0 && abs(x)<2.8) {
            float strength = smoothstep(0.0,0.045,b.w)*(1.0-smoothstep(0.18,1.0,t));
            strength *= smoothstep(-wave*0.28,2.0,sceneZ-dist);
            strength *= 0.72+0.28*value_noise(vec3(delta*0.28,t*2.0));
            vec2 shift = delta/max(r,0.01)/(scale*size*dist);
            vec2 offset = shift*(1.4*x*exp(-x*x)*strength);
            float tap = textureLod(u_depth,uv+offset,0.0).r;
            float tapZ = tap>=1.0 ? 1e5 : linear_view_depth(tap,post.projection1,post.viewport1);
            sampleUV += offset*smoothstep(-wave*0.22,1.6,tapZ-dist);
            rim += strength*(vec3(0.47,0.46,0.40)*exp(-10.0*x*x)
                            +vec3(0.16,0.12,0.08)*exp(-x*x));
        }
        float grow = 1.0-pow(max(0.0,1.0-1.7*b.w),3.0);
        float radius = 11.8*grow;
        // Short flash on nearby surfaces, followed by a slower orange afterglow.
        vec3 hit = ray*sceneZ-center;
        float flash = smoothstep(0.0,0.045,b.w)*exp(-3.8*b.w);
        float light = flash*exp(-dot(hit,hit)/220.0);
        if (post.local_lights.x > 0.5 && b.w < 1.65) {
            float heat = flash + 0.42 * grow * (1.0 - smoothstep(0.18,1.65,b.w));
            vec3 tint = mix(vec3(1.0,0.67,0.32), vec3(1.0,0.24,0.04), grow);
            rim += tint * heat * volumeLight(ray, sceneZ, center, 19.0 + 17.0*grow);
        }
        float seed = fract(dot(b.xyz,vec3(.071,.12,.027)))*17.0;
        if (r<32.0) blastSmoke(fire,delta,toView,b.w,seed,sceneZ-dist);
        if (b.w>=1.25) continue;
        if (r<36.0) rim += blastSparks(delta,toView,b.w,seed,sceneZ-dist);
        if (r<radius*(1.5+0.65*smoothstep(0.05,1.12,b.w)) && sceneZ>dist-radius)
            compositeBlast(fire,fireball(delta/radius,toView,radius,b.w,seed,sceneZ-dist));
        rim += vec3(0.69,0.35,0.12)*light*(1.0-0.7*fire.a);
    }
    sampleUV = clamp(sampleUV,post.src_rect.xy+0.5/size,post.src_rect.xy+post.src_rect.zw-0.5/size);
}
