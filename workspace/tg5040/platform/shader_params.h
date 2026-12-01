// Parameters for the PT shader (EFFECT_PT). Header-only so shader_params_test.c can run on the host.
// The resolved values are baked into the shader source (SP_bake) and compiled as constants.
// Precedence: the shader's own #pragma defaults < USERDATA_PATH/pt-shader.cfg < env vars named after the
// parameter (the GB/GBC/GBA paks export PT_GAME_SYSTEM) < USERDATA_PATH/pt-shader-<TAG>.cfg (one per system).
// Every value is clamped to the pragma's range.
#ifndef SHADER_PARAMS_H
#define SHADER_PARAMS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SP_MAX 64

typedef struct {
	char name[64];
	float value, min, max;
} ShaderParam;

typedef struct {
	ShaderParam p[SP_MAX];
	int count;
} ShaderParams;

// RetroArch syntax: #pragma parameter NAME "label" default min max step
static void SP_parsePragmas(ShaderParams* sp, const char* src) {
	sp->count = 0;
	for (const char* l = src; l && *l; ) {
		const char* nl = strchr(l, '\n');
		if (!strncmp(l, "#pragma parameter", 17) && sp->count < SP_MAX) {
			ShaderParam* p = &sp->p[sp->count];
			const char* q = strchr(l, '"');
			const char* q2 = q ? strchr(q + 1, '"') : NULL;
			if (q2 && (!nl || q2 < nl) && sscanf(l + 17, " %63s", p->name) == 1 &&
			    sscanf(q2 + 1, "%f %f %f", &p->value, &p->min, &p->max) == 3) sp->count++;
		}
		l = nl ? nl + 1 : NULL;
	}
}

static int SP_set(ShaderParams* sp, const char* name, float v) {
	for (int i = 0; i < sp->count; i++) {
		ShaderParam* p = &sp->p[i];
		if (strcmp(p->name, name)) continue;
		p->value = !(v >= p->min) ? p->min : v > p->max ? p->max : v; // !(>=) also catches NaN, which would not compile
		return 1;
	}
	return 0;
}

// "NAME = value" per line; anything else (comments, unknown names, junk) is ignored.
static void SP_applyFile(ShaderParams* sp, FILE* f) {
	char line[256], name[64];
	float v;
	while (fgets(line, sizeof(line), f)) {
		if (sscanf(line, " %63[A-Za-z0-9_] = %f", name, &v) == 2) SP_set(sp, name, v);
	}
}

// Bakes the resolved values into the shader as compile-time constants: every line "#define NAME ..." whose NAME is
// a parameter is rewritten with our value, for compiling WITHOUT PARAMETER_UNIFORM (the shader's fallback path), so
// the GLSL compiler can fold away branches the settings switch off. Returns the number of lines rewritten, or -1 if
// out is too small. Values get a decimal point: GLSL ES 1.00 has no implicit int->float conversion.
static int SP_bake(const ShaderParams* sp, const char* src, char* out, size_t outsz) {
	size_t o = 0;
	int baked = 0;
	for (const char* l = src; *l; ) {
		const char* nl = strchr(l, '\n');
		size_t len = nl ? (size_t)(nl - l) + 1 : strlen(l);
		char name[64];
		int i = sp->count;
		if (!strncmp(l, "#define ", 8) && sscanf(l + 8, "%63s", name) == 1)
			for (i = 0; i < sp->count && strcmp(sp->p[i].name, name); i++);
		int n = i < sp->count
			? snprintf(out + o, outsz - o, "#define %s %.6f\n", name, sp->p[i].value)
			: snprintf(out + o, outsz - o, "%.*s", (int)len, l);
		if (n < 0 || (size_t)n >= outsz - o) return -1;
		o += n;
		baked += i < sp->count;
		l += len;
	}
	return baked;
}

static void SP_applyEnv(ShaderParams* sp) {
	for (int i = 0; i < sp->count; i++) {
		const char* e = getenv(sp->p[i].name);
		char* end;
		if (!e || !*e) continue;
		float v = strtof(e, &end);
		if (end != e) SP_set(sp, sp->p[i].name, v);
	}
}

#endif
