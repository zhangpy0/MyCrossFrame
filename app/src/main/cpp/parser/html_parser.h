#ifndef HTML_PARSER_H
#define HTML_PARSER_H

#ifdef __cplusplus
extern "C" {
#endif

#include "native_node.h"

/**
 * HTML解析结果结构
 */
typedef struct {
    NativeNode* root;           // 解析后的DOM树根节点
    char** scripts;             // 提取的JavaScript脚本数组
    int scriptCount;            // JavaScript脚本数量
    bool success;               // 解析是否成功
    char* errorMessage;         // 错误信息（如果有）
} HtmlParseResult;

/**
 * 解析HTML字符串，返回NativeNode树和内联JavaScript脚本
 * 
 * @param html_content HTML字符串内容
 * @return HtmlParseResult 包含解析结果的结构体
 */
HtmlParseResult* parse_html(const char* html_content);

/**
 * 释放解析结果的内存
 * 
 * @param result 要释放的解析结果
 */
void html_parse_result_destroy(HtmlParseResult* result);

/**
 * 从DOM树中提取所有JavaScript脚本
 * 
 * @param node 要搜索的节点
 * @param scripts 脚本数组指针的指针
 * @param count 脚本数量指针
 */
void extract_javascript_scripts(NativeNode* node, char*** scripts, int* count);

/**
 * 将NativeNode转换为JSON字符串（用于Android JNI）
 * 
 * @param node 要转换的节点
 * @return JSON字符串，需要调用者释放内存
 */
char* native_node_to_json(const NativeNode* node);

/**
 * 将JavaScript脚本数组转换为JSON数组字符串
 * 
 * @param scripts 脚本数组
 * @param count 脚本数量
 * @return JSON数组字符串，需要调用者释放内存
 */
char* scripts_to_json(char** scripts, int count);

#ifdef __cplusplus
}
#endif

#endif // HTML_PARSER_H


