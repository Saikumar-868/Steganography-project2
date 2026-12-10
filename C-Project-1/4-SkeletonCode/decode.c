#include "decode.h"
#include <stdio.h>
#include <string.h>
#include "common.h"
#include "types.h"

Status open_decode_files(decodeInfo* decInfo)
{
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");// it can open the stego image for reading
    if (decInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "Error: Unable to open image %s\n",
                decInfo->stego_image_fname);
        return e_failure;
    }
    decInfo->fptr_secret = fopen(decInfo->secret_fname, "wb"); //  the can open secret output file for writing
    if (decInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "Error: Unable to create secret file %s\n",
                decInfo->secret_fname);
        return e_failure;
    }
    return e_success;
}
Status read_and_validate_decode_args(int argc, char* argv[], decodeInfo* decInfo)
{
    if (argc != 4) // checking for arguments 
    {
        printf("Invalid arguments or decoding\n");
        printf("Usage: ./a.out -d <stego_image.bmp> <output_file>\n");
        return e_failure;
    }
    decInfo->stego_image_fname = argv[2];
    decInfo->secret_fname = argv[3];

    return e_success;
}

Status skip_bmp_header(FILE* fptr_stego_image)
{
    if (fseek(fptr_stego_image, 54, SEEK_SET) != 0)// bmp header is 54 bytes
    {
        printf("Failed to skip");
        return e_failure;
    }
    return e_success;
}
Status decode_magic_string(decodeInfo* decInfo)
{
    char magic_str[3] = {0};// read magic string from image
    if (decode_image_to_data(magic_str, 2, decInfo->fptr_stego_image) !=
        e_success)
    {
        printf("Failed to decode magic string\n");
        return e_failure;
    }
    if (strcmp(magic_str, MAGIC_STRING) != 0)// check magic string
    {
        printf("Magic string not found");
        return e_failure;
    }

    printf("Magic string decoded successfully: %s\n", magic_str);
    return e_success;
}
Status decode_image_to_data(char* data, int size, FILE* fptr_stego_image)
{
    char buffer[8];
    int i;
    for (i = 0; i < size; i++)
    {
        if (fread(buffer, 1, 8, fptr_stego_image) != 8)
        {
            printf("Error in reading from stego");
            return e_failure;
        }
        if (decode_lsb_to_byte(&data[i], buffer) != e_success)
        {
            printf("Error decoding byte\n");
            return e_failure;
        }
    }
    return e_success;
}
Status decode_lsb_to_byte(char* data, char* image_buffer)
{
    int i;
    *data = 0;
    for (i = 0; i < 8; i++)// extract LSBs to form byte
    {
        *data = (*data << 1) | (image_buffer[i] & 1);
    }

    return e_success;
}
Status decode_secret_file_extn_size(decodeInfo* decInfo)
{
    char buffer[32];
    long size = 0;
    if (fread(buffer, 1, 32, decInfo->fptr_stego_image) != 32)// read 32 bytes from stego image
    {
        printf("Failed to read extension size\n");
        return e_failure;
    }
    if (decode_lsb_to_size(&size, buffer) != e_success) // decode size from lsb
    {
        printf("Failed to decode extension size\n");
        return e_failure;
    }
    decInfo->extn_secret_file_size = (int)size;// store extension size

    return e_success;
}
Status decode_lsb_to_size(long* data, char* image_buffer)
{
    int i;
    *data = 0;
    for (i = 0; i < 32; i++)// extract 32 bits from LSBs
    {
        *data = (*data << 1) | (image_buffer[i] & 1);
    }
    return e_success;
}
Status decode_secret_file_size(decodeInfo* decInfo)
{
    char buffer[32];
    if (fread(buffer, 1, 32, decInfo->fptr_stego_image) != 32) // read 32 bytes
    {
        printf("failed to read extension size\n");
        return e_failure;
    }
    if (decode_lsb_to_size(&decInfo->size_output_file, buffer) != e_success) // decode secret file
    {
        printf("Failed to decode extension size\n");
        return e_failure;
    }

    return e_success;
}
Status decode_secret_file_extn(decodeInfo* decInfo)
{
    if (decode_image_to_data(decInfo->extn_secret_file,
                             decInfo->extn_secret_file_size,
                             decInfo->fptr_stego_image) != e_success)// decode file extension
    {
        printf("Failed to decode secret file\n");
        return e_failure;
    }

    decInfo->extn_secret_file[decInfo->extn_secret_file_size] = '\0';

    printf("decode extension: %s\n", decInfo->extn_secret_file);

    return e_success;
}
Status decode_secret_file_data(decodeInfo* decInfo)
{
    char ch;
    char buffer[8];
    int i;
    for (i = 0; i < decInfo->size_output_file; i++)// decode secret file data
    {
        if (fread(buffer, 1, 8, decInfo->fptr_stego_image) != 8)
        {
            printf("failed to read encoded data\n");
            return e_failure;
        }
        if (decode_lsb_to_byte(&ch, buffer) != e_success)
        {
            printf("Failed to decode byte\n");
            return e_failure;
        }
        if (fwrite(&ch, 1, 1, decInfo->fptr_secret) != 1)
        {
            printf("Failed to write decode data\n");
            return e_failure;
        }
    }

    printf("Secret file data decoded successfully\n");
    return e_success;
}
Status do_decoding(decodeInfo* decInfo)
{
    if (open_decode_files(decInfo) == e_success)
    {
        printf("Files opend successfully\n");
    }
    else
    {
        printf("failed to open files\n");
        return e_failure;
    }
    if (skip_bmp_header(decInfo->fptr_stego_image) == e_success) // skip BMP header
    {
        printf("BMP header skipped successfully\n");
    }
    else
    {
        printf("failed to skip BMP header\n");
        return e_failure;
    }
    if (decode_magic_string(decInfo) == e_success)// decode magic string
    {
        printf("Magic string decode successfully\n");
    }
    else
    {
        printf("Magic string mnot matched\n");
        return e_failure;
    }
    // decode secret file extension
    if (decode_secret_file_extn_size(decInfo) == e_success)
    {
        printf("Secret file extension size decoded successfully\n");
    }
    else
    {
        printf("Failed to decode extension size\n");
        return e_failure;
    }
    // decode secret file size extension
    if (decode_secret_file_extn(decInfo) == e_success)
    {
        printf("Secret file extension decoded successfully\n");
    }
    else
    {
        printf("Failed to decode extension\n");
        return e_failure;
    }
    // decode secret file size
    if (decode_secret_file_size(decInfo) == e_success)
    {
        printf("Secret file size deecoded successfully\n");
    }
    else
    {
        printf("failed to decode secret file size\n");
        return e_failure;
    }
    // decode secret file data
    if (decode_secret_file_data(decInfo) == e_success)
    {
        printf("Secret file data decoded successfully\n");
    }
    else
    {
        printf("Failed to decoded secret file data\n");
        return e_failure;
    }
    printf("decoding completed succesfully\n");
    return e_success;
}