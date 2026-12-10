#include "encode.h"
#include <stdio.h>
#include <string.h>
#include "common.h"
#include "types.h"
/* Function Definitions */
uint get_image_size_for_bmp(FILE* fptr_image)
{
    uint width, height;
    fseek(fptr_image, 18, SEEK_SET);
    // Read the width of image (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);
    // Read the height of image  (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);
    return width * height * 3;//return the capity of image
}
Status open_files(EncodeInfo* encInfo)
{
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");//source image file
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n",
                encInfo->src_image_fname);
        return e_failure;
        }
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");// sceret file 
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n",encInfo->secret_fname);
        return e_failure;
    }
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");//stego image
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n",
                encInfo->stego_image_fname);

        return e_failure;
    }
    return e_success;// return sucess
}
Status read_and_validate_encode_args(int argc, char* argv[],EncodeInfo* encInfo)
{
    if (argc != 4 && argc != 5)// it will check valid arguments 
    {
        return e_failure;
    }
    else if (strstr(argv[2], ".bmp") == NULL)// it will check source image file and bmp file
    {
        return e_failure;
    }
    else if (strstr(argv[3], ".txt") == NULL && strstr(argv[3], ".c") == NULL && strstr(argv[3], ".sh") == NULL)// it can check scret file supported or not
    {
        return e_failure;
    }
    else
    {
        encInfo->src_image_fname = argv[2];// source image file
        encInfo->secret_fname = argv[3];
        strcpy(encInfo->extn_secret_file, strchr(argv[3], '.'));// storing 
        if (argc == 5)
        {
            encInfo->stego_image_fname = argv[4];
        }
        else
        {
            encInfo->stego_image_fname = "stego.bmp";
        }
        return e_success;
    }
}
uint get_file_size(FILE* fptr)
{
    uint size;
    fseek(fptr, 0, SEEK_END);  // move file pointer to end
    size = ftell(fptr);        // get current position
    rewind(fptr);              // bring pointer back to beginning
    return size;
}
Status check_capacity(EncodeInfo* encInfo)
{
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image); //total capicity of the source BMP image
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);//  size of the secret file in bytes
    uint required_capacity;// required capcity calculate
    required_capacity = (strlen(MAGIC_STRING) * 8) + (sizeof(int) * 8) + (strlen(encInfo->extn_secret_file) * 8) +
                        (sizeof(int) * 8) + (encInfo->size_secret_file * 8);
    if (encInfo->image_capacity >= required_capacity)// it can check image capacity
    {
        return e_success;
    }
    else
    {
        return e_failure;
    }
}
Status copy_bmp_header(FILE* fptr_src_image, FILE* fptr_dest_image)
{
    char buffer[54];// buffer for 54 bytes BMP header
    rewind(fptr_src_image);
    if (fread(buffer, 54, 1, fptr_src_image) != 1)
    {
        printf("Failed reading\n");
        return e_failure;
    }
    if (fwrite(buffer, 54, 1, fptr_dest_image) != 1)
    {
        printf("Failed reading");
        return e_failure;
    }
    printf("copied successfully\n");
    return e_success;
}
Status encode_byte_to_lsb(char data, char* image_buffer)
{
    int i;
    for (i = 0; i < 8; i++) // loop through 8 bits
    {
        image_buffer[i] = (image_buffer[i] & 0xFE) | (data >> (7 - i) & 1);
    }
    return e_success;
}
Status encode_data_to_image(const char* data, int size, FILE* fptr_src_image,
                            FILE* fptr_stego_image)
{
    char buffer[8];
    int i;
    for (i = 0; i < size; i++)//encode each byte of data
    {
        if (fread(buffer, 1, 8, fptr_src_image) != 8)// read source of bytes
        {
            printf("Error reading from source image\n");
            return e_failure;
        }
        encode_byte_to_lsb(data[i], buffer);// encode one byte into image buffer
        if (fwrite(buffer, 1, 8, fptr_stego_image) != 8)
        {
            printf("Error writing to stego image\n");
            return e_failure;
        }
    }
    return e_success;
}
Status encode_magic_string(const char* magic_string, EncodeInfo* encInfo)
{
    // encode magic string into image
    if (encode_data_to_image(magic_string, strlen(magic_string), encInfo->fptr_src_image,encInfo->fptr_stego_image) == e_success)
    {
        printf("Magic string encoded into image successfully\n");
        return e_success;
    }
    else
    {
        printf("Failed to encode magic string\n");
        return e_failure;
    }
}
Status encode_size_to_lsb(int data, char* image_buffer)
{
    int i;
    for (i = 0; i < 32; i++) // loop for 32 bits
    {
        char bit = (data >> (31 - i) & 0x01);// clear LSB
        image_buffer[i] = image_buffer[i] & 0xFE;// set LSB with data bit
        image_buffer[i] = image_buffer[i] | bit;
    }
    return e_success;
}
Status encode_secret_file_extn_size(long file_size, EncodeInfo* encInfo)
{
    {
        char buffer[32];
        // read 32 bytes from source image
        if (fread(buffer, 1, 32, encInfo->fptr_src_image) != 32)
        {
            printf("Failed to read\n");
            return e_failure;
        }
        // encode file size into LSB
        if (encode_size_to_lsb(file_size, buffer) != e_success)
        {
            printf("failed to encode\n");
            return e_failure;
        }
        if (fwrite(buffer, 1, 32, encInfo->fptr_stego_image) != 32)   // write modified bytes to stego image
        {
            printf("failed to write\n");
            return e_failure;
        }
    }
    return e_success;
}
Status encode_secret_file_extn(const char* file_extn, EncodeInfo* encInfo)
{
    // encode file extension into image
    if (encode_data_to_image(file_extn, strlen(file_extn),encInfo->fptr_src_image,encInfo->fptr_stego_image) == e_success)
    {
        return e_success;
    } else
    {
        printf("Failed to encode\n");
        return e_failure;
    }
}
Status encode_secret_file_size(long file_size, EncodeInfo* encInfo)
{
    char buffer[32];
    // it will read 32 bytes from source image
    if (fread(buffer, 1, 32, encInfo->fptr_src_image) != 32)
    {
        printf("Failed to read image\n");
        return e_failure;
    }
    if (encode_size_to_lsb(file_size, buffer) != e_success)  //  file into LSB
    {
        printf("Failed to encode\n");
        return e_failure;
    }
    if (fwrite(buffer, 1, 32, encInfo->fptr_stego_image) != 32)// write encoded data to stego image
    {
        printf("failed to write\n");
        return e_failure;
    }
    return e_success;
}
Status encode_secret_file_data(EncodeInfo* encInfo)
{
    char buffer[encInfo->size_secret_file];// Read secret file data
    if (fread(buffer, 1, encInfo->size_secret_file, encInfo->fptr_secret) != encInfo->size_secret_file)
    {
        printf("Failed to read\n");
        return e_failure;
    }
    if (encode_data_to_image(buffer, encInfo->size_secret_file, 
        encInfo->fptr_src_image,encInfo->fptr_stego_image) != e_success)//  secret data into image
    {
        printf("Failed to encode\n");
        return e_failure;
    }
    return e_success;
}
Status copy_remaining_img_data(FILE* fptr_src, FILE* fptr_dest)
{
    char buffer; // copy remaining bytes
    while (fread(&buffer, 1, 1, fptr_src) == 1)
    {
        if (fwrite(&buffer, 1, 1, fptr_dest) != 1)// write to destination image
        {
            printf("Failed to write remaining data\n");
            return e_failure;
        }
    }
    return e_success;
}
Status do_encoding(EncodeInfo* encInfo)
{
    if (open_files(encInfo) == e_success) // open all required files
    {
        printf("File open successfully\n");
    }
    else
    {
        printf("Failed to open file\n");
        return e_failure;
    }
    if (check_capacity(encInfo) == e_success) // it will check image capacity
    {
        printf("Image has sufficient cpacity\n");
    }
    else
    {
        printf("Insufficient image cpacity\n");
        return e_failure;
    }
    if (copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)// copy bmp reader
    {
        printf("BMP header copied successfully\n");
    }
    else
    {
        printf("Failed to copy BMP header\n");
        return e_failure;
    }
    if (encode_magic_string(MAGIC_STRING, encInfo) == e_success)// magic string
    {
        printf("Magic string encoded successfully\n");
    }
    else
    {
        printf("Failed to encode magic string\n");
        return e_failure;
    }
    if (encode_secret_file_extn_size(strlen(encInfo->extn_secret_file),encInfo) == e_success)// encode secret file extension size
    {
        printf("Secret file extension size encoded successfully\n");
    }
    else
    {
        printf("Failed to encode\n");
        return e_failure;
    }
    if (encode_secret_file_extn(encInfo->extn_secret_file, encInfo) == e_success)// sceret file extension
    {
        printf("secret file extension encoded successfully\n");
    }
    else
    {
        printf("Failed ti encode\n");
        return e_failure;
    }
    if (encode_secret_file_size(encInfo->size_secret_file, encInfo) == e_success) // encode secret file size
    {
        printf("Secret file size encoded successfully\n");
    }
    else
    {
        printf("failed to encode size\n");
        return e_failure;
    }
    if (encode_secret_file_data(encInfo) == e_success)   // encoede secret file data
    {
        printf("Secret file data encoded successfully\n");
    }
    else
    {
        printf("Failed to encode secret file\n");
        return e_failure;
    }
    if (copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)// copy remaining image data
    {
        printf("remaining image data copied successfully\n");
    }
    else
    {
        printf("failed to copy remaining image data\n");
        return e_failure;
    }
    return e_success;
}
