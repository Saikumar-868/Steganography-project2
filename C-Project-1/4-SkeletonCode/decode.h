#ifndef DECODE_H
#define DECODE_H
#include <stdio.h>
#include "common.h"
#include "types.h"
#define MAX_SECRET_BUF_SIZE 1
#define MAX_IMAGE_BUF_SIZE (MAX_SECRET_BUF_SIZE * 8)
#define MAX_FILE_SUFFIX 5

typedef struct _DecodeInfo
{
    char* secret_fname;// output Secret File Info 
    FILE* fptr_secret;
    int extn_secret_file_size;
    char extn_secret_file[MAX_FILE_SUFFIX];
    long size_output_file;
    char* stego_image_fname;  // encoded Image Info 
    FILE* fptr_stego_image;

} decodeInfo;
OperationType check_operation_type(char* argv[]);//Decoding function prototype 
Status read_and_validate_decode_args(int argc, char* argv[],
                                     decodeInfo* encInfo);// Read and validate Encode args from argv 
Status do_decoding(decodeInfo* deInfo);//Perform the encoding 
Status open_decode_files(decodeInfo* decInfo);//Get File pointers for i/p and o/p files
Status skip_bmp_header(FILE* fptr_stego_image);// skip bmp header 

Status decode_magic_string(decodeInfo* decInfo);//Store Magic String 

Status decode_secret_file_extn_size(decodeInfo* decInfo);// Decode secret file extn size 

Status decode_secret_file_extn(decodeInfo* decInfo);// Decode secret file extenstion 

Status decode_secret_file_size(decodeInfo* decInfo);// Decode secret file size 

Status decode_secret_file_data(decodeInfo* decInfo);// Decode secret file data

Status decode_image_to_data(char* data, int size, FILE* fptr_stego_image);//Decode function, which does the real decoding 
Status decode_lsb_to_byte(char *data, char* image_buffer);// Decode a byte into LSB of image data array
Status decode_lsb_to_size(long* data, char* image_buffer);//Decode a byte into LSB of image data array 

#endif
