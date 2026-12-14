#pragma once

#include <png.h>
#include <stdlib.h>

//lv_image_dsc_t struct
typedef struct
{
    struct
    {
        uint32_t magic : 8;
        uint32_t cf : 8;
        uint32_t flags : 16;
        uint16_t w;
        uint16_t h;
        uint16_t stride;
        uint16_t reserved;
    } header;
    uint32_t data_size;
    const uint8_t *data;
    const void *reserved;
} imageDsc_t;

inline imageDsc_t* pngToDsc(const char *imagePath)
{
    FILE *fp = fopen(imagePath, "rb");
    if(fp == NULL){printf("fopen error: %s\n", imagePath); return NULL;}

    png_structp pngPtr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if(!pngPtr){fclose(fp); return NULL;}

    png_infop infoPtr = png_create_info_struct(pngPtr);
    if(!infoPtr){png_destroy_read_struct(&pngPtr, NULL, NULL); fclose(fp); return NULL;}

    if(setjmp(png_jmpbuf(pngPtr))){png_destroy_read_struct(&pngPtr, &infoPtr, NULL); fclose(fp); return NULL;}

    png_init_io(pngPtr, fp);
    png_read_info(pngPtr, infoPtr);

    uint32_t width = png_get_image_width(pngPtr, infoPtr);
    uint32_t height = png_get_image_height(pngPtr, infoPtr);
    png_byte colorType = png_get_color_type(pngPtr, infoPtr);
    png_byte bitDepth  = png_get_bit_depth(pngPtr, infoPtr);

    if(bitDepth == 16){png_set_strip_16(pngPtr);}
    if(colorType == PNG_COLOR_TYPE_PALETTE){png_set_palette_to_rgb(pngPtr);}
    if(colorType == PNG_COLOR_TYPE_GRAY && bitDepth < 8){png_set_expand_gray_1_2_4_to_8(pngPtr);}
    if(png_get_valid(pngPtr, infoPtr, PNG_INFO_tRNS)){png_set_tRNS_to_alpha(pngPtr);}
    if(colorType == PNG_COLOR_TYPE_RGB || colorType == PNG_COLOR_TYPE_GRAY){png_set_add_alpha(pngPtr, 0xFF, PNG_FILLER_AFTER);}
    if(colorType == PNG_COLOR_TYPE_GRAY || colorType == PNG_COLOR_TYPE_GRAY_ALPHA){png_set_gray_to_rgb(pngPtr);}

    png_read_update_info(pngPtr, infoPtr);
    size_t rowBytes = png_get_rowbytes(pngPtr, infoPtr);
    size_t dataSize = rowBytes * height;
    uint8_t *pixelBuffer = (uint8_t *)malloc(dataSize);
    imageDsc_t *dsc = (imageDsc_t *)malloc(sizeof(imageDsc_t));

    if(!pixelBuffer || !dsc)
    {
        free(pixelBuffer);
        free(dsc);
        png_destroy_read_struct(&pngPtr, &infoPtr, NULL);
        fclose(fp);
        return NULL;
    }

    png_bytep *rowPointers = (png_bytep *)malloc(sizeof(png_bytep) * height);
    for(uint32_t y = 0; y < height; y++){rowPointers[y] = pixelBuffer + (y * rowBytes);}
    png_read_image(pngPtr, rowPointers);
    free(rowPointers);

    for(size_t i = 0; i < dataSize; i += 4)
    {
        uint8_t r = pixelBuffer[i];
        uint8_t b = pixelBuffer[i + 2];
        pixelBuffer[i]     = b;
        pixelBuffer[i + 2] = r;
    }

    png_destroy_read_struct(&pngPtr, &infoPtr, NULL);
    fclose(fp);

    dsc->header.magic = 0x19;//LV_IMAGE_HEADER_MAGIC
    dsc->header.cf = 0x10;   //LV_COLOR_FORMAT_ARGB8888
    dsc->header.flags = 0;
    dsc->header.w = (uint16_t)width;
    dsc->header.h = (uint16_t)height;
    dsc->header.stride = (uint16_t)rowBytes;
    dsc->header.reserved = 0;
    dsc->data_size = (uint32_t)dataSize;
    dsc->data = pixelBuffer;
    dsc->reserved = NULL;

    return dsc;
}

inline void freeImageDsc(imageDsc_t *dsc)
{
    if(dsc)
    {
        if(dsc->data){free((void *)dsc->data);}
        free(dsc);
    }
}
