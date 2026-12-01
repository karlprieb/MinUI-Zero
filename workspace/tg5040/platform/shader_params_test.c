// Host test for shader_params.h. argv[1] = the vendored PT_SkyWalker541.glsl.
#include <assert.h>
#include <math.h>
#include "shader_params.h"

static float get(ShaderParams* sp, const char* name) {
	for (int i = 0; i < sp->count; i++) if (!strcmp(sp->p[i].name, name)) return sp->p[i].value;
	assert(!"missing param");
	return 0;
}

int main(int argc, char** argv) {
	ShaderParams sp;
	SP_parsePragmas(&sp,
		"#pragma parameter A \"label with spaces\" 0.5 0.0 1.0 0.01\n"
		"  #pragma parameter INDENTED \"x\" 1 0 2 1\n" // not at line start: ignored
		"#pragma parameter BROKEN \"no numbers\"\n"
		"#pragma parameter B \"b\" 2.0 0.0 4.0 1.0");   // no trailing newline
	assert(sp.count == 2 && !strcmp(sp.p[0].name, "A") && !strcmp(sp.p[1].name, "B"));
	assert(get(&sp, "A") == 0.5f && get(&sp, "B") == 2.0f);

	FILE* f = tmpfile();
	fputs("# comment\nA = 0.25\nB=9\nUNKNOWN = 3\ngarbage line\n", f);
	rewind(f);
	SP_applyFile(&sp, f);
	fclose(f);
	assert(get(&sp, "A") == 0.25f);
	assert(get(&sp, "B") == 4.0f); // clamped to max
	SP_set(&sp, "A", NAN);
	assert(get(&sp, "A") == 0.0f); // NaN (a "nan" typo parses) clamps to min instead of breaking the compile
	SP_set(&sp, "A", 0.25f);

	setenv("B", "1", 1);
	setenv("A", "notanumber", 1);
	SP_applyEnv(&sp);
	assert(get(&sp, "B") == 1.0f); // env beats file
	assert(get(&sp, "A") == 0.25f); // unparsable env ignored

	assert(argc > 1);
	FILE* g = fopen(argv[1], "rb");
	assert(g);
	static char src[1 << 16];
	size_t n = fread(src, 1, sizeof(src) - 1, g);
	fclose(g);
	src[n] = 0;
	SP_parsePragmas(&sp, src);
	assert(sp.count == 31); // PT v2.1.0 ships 31 parameters
	assert(get(&sp, "PT_GAME_SYSTEM") == 2.0f && get(&sp, "PT_PIXEL_EFFECT") == 1.0f);

	// Baking: every fallback #define of a parameter (5 vertex + 27 fragment) gets our value, as a float literal.
	SP_set(&sp, "PT_GAME_SYSTEM", 4);
	SP_set(&sp, "PT_DARKEN_PICTURE", 10);
	static char out[(1 << 16) + 4096];
	assert(SP_bake(&sp, src, out, sizeof(out)) == 32);
	assert(strstr(out, "\n#define PT_GAME_SYSTEM 4.000000\n"));
	assert(strstr(out, "\n#define PT_DARKEN_PICTURE 10.000000\n"));
	assert(!strstr(out, "#define PT_GAME_SYSTEM                   2.0"));
	assert(strstr(out, "float getBrightness(vec3 c)") && strstr(strstr(out, "void main()") + 1, "void main()")); // rest copied
	if (argc > 2) { FILE* w = fopen(argv[2], "w"); assert(w); fputs(out, w); fclose(w); } // for a glslang check
	assert(SP_bake(&sp, src, out, 100) == -1); // too small: refused, not truncated
	puts("shader_params: ok");
	return 0;
}
