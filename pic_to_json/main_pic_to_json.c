#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <json-c/json.h>  // json-c库头文件

// 自定义Base64编码函数
char* base64_encode(const unsigned char* data, size_t input_length) {
    const char base64_chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t output_length = 4 * ((input_length + 2) / 3);  // 计算输出长度: $\lceil \frac{n}{3} \rceil \times 4$
    char* encoded_data = malloc(output_length + 1);  // +1 for null terminator
    if (encoded_data == NULL) return NULL;

    size_t i, j;
    for (i = 0, j = 0; i < input_length;) {
        uint32_t octet_a = i < input_length ? data[i++] : 0;
        uint32_t octet_b = i < input_length ? data[i++] : 0;
        uint32_t octet_c = i < input_length ? data[i++] : 0;
        uint32_t triple = (octet_a << 16) | (octet_b << 8) | octet_c;

        encoded_data[j++] = base64_chars[(triple >> 18) & 0x3F];
        encoded_data[j++] = base64_chars[(triple >> 12) & 0x3F];
        encoded_data[j++] = base64_chars[(triple >> 6) & 0x3F];
        encoded_data[j++] = base64_chars[triple & 0x3F];
    }

    // 处理填充字符
    if (input_length % 3 == 1) {
        encoded_data[output_length - 2] = '=';
        encoded_data[output_length - 1] = '=';
    } else if (input_length % 3 == 2) {
        encoded_data[output_length - 1] = '=';
    }

    encoded_data[output_length] = '\0';  // 添加字符串结束符
    return encoded_data;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "用法: %s <输入图片路径> <输出JSON路径>\n", argv[0]);
        return 1;
    }

    const char* input_image = argv[1];
    const char* output_json = argv[2];

    // 步骤1: 读取图片二进制数据
    FILE* file = fopen(input_image, "rb");
    if (!file) {
        perror("无法打开图片文件");
        return 1;
    }
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);
    unsigned char* image_data = malloc(file_size);
    if (!image_data) {
        perror("内存分配失败");
        fclose(file);
        return 1;
    }
    fread(image_data, 1, file_size, file);
    fclose(file);

    // 步骤2: Base64编码图片数据
    char* base64_image = base64_encode(image_data, file_size);
    free(image_data);  // 释放原始数据内存
    if (!base64_image) {
        perror("Base64编码失败");
        return 1;
    }

    // 步骤3: 创建JSON对象
    json_object* json = json_object_new_object();
    json_object_object_add(json, "image", json_object_new_string(base64_image));
    free(base64_image);  // 释放Base64字符串内存

    // 添加元数据
    json_object* metadata = json_object_new_object();
    json_object_object_add(metadata, "name", json_object_new_string(input_image));
    json_object_object_add(metadata, "size", json_object_new_int(file_size));
    json_object_object_add(json, "metadata", metadata);

    // 步骤4: 序列化JSON并输出到文件
    const char* json_str = json_object_to_json_string_ext(json, JSON_C_TO_STRING_PRETTY);
    FILE* out_file = fopen(output_json, "w");
    if (!out_file) {
        perror("无法创建JSON文件");
        json_object_put(json);  // 释放JSON对象内存
        return 1;
    }
    fprintf(out_file, "%s\n", json_str);
    fclose(out_file);
    json_object_put(json);  // 释放JSON对象内存

    printf("转换成功! JSON输出到: %s\n", output_json);
    return 0;
}

