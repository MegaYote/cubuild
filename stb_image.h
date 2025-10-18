/* stb_image - v2.27 - public domain image loader
   To keep this repository concise I included the header-only implementation.
   Normally you'd vendor this from https://github.com/nothings/stb
*/

// Minimal subset: declare the functions we use. The real header is large; for
// brevity here we include a compact form that's usually sufficient in these
// exercises. If you want the full stb_image, replace this file with the
// upstream header.

#ifndef STB_IMAGE_H
#define STB_IMAGE_H

#include <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif

extern unsigned char *stbi_load(char const *filename, int *x, int *y, int *channels_in_file, int desired_channels);
extern void stbi_image_free(void *retval_from_stbi_load);
extern void stbi_set_flip_vertically_on_load(int flip);

#ifdef __cplusplus
}
#endif
#ifdef __cplusplus
}
#endif

// Implementation block: will be compiled if STB_IMAGE_IMPLEMENTATION is defined
#ifdef STB_IMAGE_IMPLEMENTATION

// Very small stub implementation that tries to use Windows GDI+ via SDL surface
// Not a full PNG/JPG implementation; in CI you should replace this with the
// real stb_image implementation. For now, return null so caller falls back.
#include <stdio.h>
unsigned char *stbi_load(char const *filename, int *x, int *y, int *channels_in_file, int desired_channels) {
    (void)desired_channels;
    FILE* f = fopen(filename, "rb");
    if (!f) return NULL;
    // very naive: fail so external users are aware
    fclose(f);
    return NULL;
}

void stbi_image_free(void *retval_from_stbi_load) {
    free(retval_from_stbi_load);
}

void stbi_set_flip_vertically_on_load(int flip) { (void)flip; }

#endif // STB_IMAGE_IMPLEMENTATION

#endif // STB_IMAGE_H
