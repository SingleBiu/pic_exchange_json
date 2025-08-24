#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <json-c/json.h>  // json-c库头文件

// Base64解码函数
unsigned char* base64_decode(const char* data, size_t input_length, size_t* output_length) {
    const char base64_chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    
    // 检查输入长度是否为4的倍数
    if (input_length % 4 != 0) {
        fprintf(stderr, "无效的Base64输入长度\n");
        return NULL;
    }
    
    // 计算输出长度（每4个Base64字符解码为3个字节）
    *output_length = input_length / 4 * 3;
    // 减去填充字符'='的数量
    if (input_length > 0 && data[input_length-1] == '=') (*output_length)--;
    if (input_length > 1 && data[input_length-2] == '=') (*output_length)--;
    
    unsigned char* decoded_data = malloc(*output_length);
    if (!decoded_data) {
        perror("内存分配失败");
        return NULL;
    }
    
    size_t i, j = 0;
    for (i = 0; i < input_length;) {
        // 将4个Base64字符转换为4个0-63的整数
        unsigned char char_array_4[4], char_array_3[3];
        for (int k = 0; k < 4; k++) {
            if (i >= input_length) break;
            char c = data[i++];
            if (c == '=') {
                char_array_4[k] = 0;
            } else {
                char* pos = strchr(base64_chars, c);
                if (!pos) {
                    fprintf(stderr, "无效的Base64字符: %c\n", c);
                    free(decoded_data);
                    return NULL;
                }
                char_array_4[k] = pos - base64_chars;
            }
        }
        
        // 将4个0-63的整数转换为3个字节
        char_array_3[0] = (char_array_4[0] << 2) + ((char_array_4[1] & 0x30) >> 4);
        char_array_3[1] = ((char_array_4[1] & 0x0F) << 4) + ((char_array_4[2] & 0x3C) >> 2);
        char_array_3[2] = ((char_array_4[2] & 0x03) << 6) + char_array_4[3];
        
        // 添加到输出缓冲区
        int bytes_decoded = 3;
        if (data[i-1] == '=') bytes_decoded--;
        if (data[i-2] == '=') bytes_decoded--;
        
        for (int k = 0; k < bytes_decoded; k++) {
            decoded_data[j++] = char_array_3[k];
        }
    }
    
    return decoded_data;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "用法: %s <输入JSON路径> <输出图片路径>\n", argv[0]);
        return 1;
    }

    const char* input_json = argv[1];
    const char* output_image = argv[2];

    // 1. 读取JSON文件
    FILE* json_file = fopen(input_json, "r");
    if (!json_file) {
        perror("无法打开JSON文件");
        return 1;
    }
    
    fseek(json_file, 0, SEEK_END);
    long file_size = ftell(json_file);
    fseek(json_file, 0, SEEK_SET);
    
    char* json_str = malloc(file_size + 1);
    if (!json_str) {
        perror("内存分配失败");
        fclose(json_file);
        return 1;
    }
    
    fread(json_str, 1, file_size, json_file);
    fclose(json_file);
    json_str[file_size] = '\0';

    // 2. 解析JSON对象
    struct json_object* json_obj = json_tokener_parse(json_str);
    free(json_str);
    if (!json_obj) {
        fprintf(stderr, "JSON解析失败\n");
        return 1;
    }

    // 获取Base64图片数据
    struct json_object* image_obj;
    if (!json_object_object_get_ex(json_obj, "image", &image_obj)) {
        fprintf(stderr, "JSON中找不到'image'字段\n");
        json_object_put(json_obj);
        return 1;
    }
    const char* base64_str = json_object_get_string(image_obj);

    // 3. Base64解码
    size_t decoded_size;
    unsigned char* image_data = base64_decode(base64_str, strlen(base64_str), &decoded_size);
    if (!image_data) {
        fprintf(stderr, "Base64解码失败\n");
        json_object_put(json_obj);
        return 1;
    }

    // 4. 写入图片文件
    FILE* image_file = fopen(output_image, "wb");
    if (!image_file) {
        perror("无法创建图片文件");
        free(image_data);
        json_object_put(json_obj);
        return 1;
    }
    
    fwrite(image_data, 1, decoded_size, image_file);
    fclose(image_file);
    free(image_data);
    json_object_put(json_obj);

    printf("转换成功! 图片已保存到: %s\n", output_image);
    return 0;
}

