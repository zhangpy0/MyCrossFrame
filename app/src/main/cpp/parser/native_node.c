#include "native_node.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * 创建一个新的NativeNode
 */
NativeNode* native_node_create(const char* tagName) {
    if (!tagName) return NULL;
    
    NativeNode* node = (NativeNode*)malloc(sizeof(NativeNode));
    if (!node) return NULL;
    
    // 初始化所有字段
    node->tagName = strdup(tagName);
    node->attributes = NULL;
    node->attributeCount = 0;
    node->styles = NULL;
    node->styleCount = 0;
    node->textContent = NULL;
    node->children = NULL;
    node->childrenCount = 0;
    
    return node;
}

/**
 * 销毁NativeNode及其所有子节点，释放内存
 */
void native_node_destroy(NativeNode* node) {
    if (!node) return;
    
    // 释放标签名
    free(node->tagName);
    
    // 释放属性
    for (int i = 0; i < node->attributeCount; i++) {
        free(node->attributes[i].key);
        free(node->attributes[i].value);
    }
    free(node->attributes);
    
    // 释放样式
    for (int i = 0; i < node->styleCount; i++) {
        free(node->styles[i].property);
        free(node->styles[i].value);
    }
    free(node->styles);
    
    // 释放文本内容
    free(node->textContent);
    
    // 递归销毁所有子节点
    for (int i = 0; i < node->childrenCount; i++) {
        native_node_destroy(node->children[i]);
    }
    free(node->children);
    
    // 释放节点本身
    free(node);
}

/**
 * 添加属性到节点
 */
bool native_node_add_attribute(NativeNode* node, const char* key, const char* value) {
    if (!node || !key || !value) return false;
    
    // 重新分配属性数组内存
    AttributePair* newAttributes = (AttributePair*)realloc(
        node->attributes, 
        (node->attributeCount + 1) * sizeof(AttributePair)
    );
    if (!newAttributes) return false;
    
    node->attributes = newAttributes;
    
    // 添加新属性
    node->attributes[node->attributeCount].key = strdup(key);
    node->attributes[node->attributeCount].value = strdup(value);
    
    if (!node->attributes[node->attributeCount].key || 
        !node->attributes[node->attributeCount].value) {
        return false;
    }
    
    node->attributeCount++;
    return true;
}

/**
 * 添加样式到节点
 */
bool native_node_add_style(NativeNode* node, const char* property, const char* value) {
    if (!node || !property || !value) return false;
    
    // 重新分配样式数组内存
    StylePair* newStyles = (StylePair*)realloc(
        node->styles, 
        (node->styleCount + 1) * sizeof(StylePair)
    );
    if (!newStyles) return false;
    
    node->styles = newStyles;
    
    // 添加新样式
    node->styles[node->styleCount].property = strdup(property);
    node->styles[node->styleCount].value = strdup(value);
    
    if (!node->styles[node->styleCount].property || 
        !node->styles[node->styleCount].value) {
        return false;
    }
    
    node->styleCount++;
    return true;
}

/**
 * 设置节点的文本内容
 */
bool native_node_set_text_content(NativeNode* node, const char* text) {
    if (!node) return false;
    
    // 释放之前的文本内容
    free(node->textContent);
    
    if (text) {
        node->textContent = strdup(text);
        return node->textContent != NULL;
    } else {
        node->textContent = NULL;
        return true;
    }
}

/**
 * 添加子节点
 */
bool native_node_add_child(NativeNode* parent, NativeNode* child) {
    if (!parent || !child) return false;
    
    // 重新分配子节点数组内存
    NativeNode** newChildren = (NativeNode**)realloc(
        parent->children, 
        (parent->childrenCount + 1) * sizeof(NativeNode*)
    );
    if (!newChildren) return false;
    
    parent->children = newChildren;
    parent->children[parent->childrenCount] = child;
    parent->childrenCount++;
    
    return true;
}

/**
 * 获取属性值
 */
const char* native_node_get_attribute(const NativeNode* node, const char* key) {
    if (!node || !key) return NULL;
    
    for (int i = 0; i < node->attributeCount; i++) {
        if (strcmp(node->attributes[i].key, key) == 0) {
            return node->attributes[i].value;
        }
    }
    
    return NULL;
}

/**
 * 获取样式值
 */
const char* native_node_get_style(const NativeNode* node, const char* property) {
    if (!node || !property) return NULL;
    
    for (int i = 0; i < node->styleCount; i++) {
        if (strcmp(node->styles[i].property, property) == 0) {
            return node->styles[i].value;
        }
    }
    
    return NULL;
}

/**
 * 打印节点树结构（用于调试）
 */
void native_node_print(const NativeNode* node, int depth) {
    if (!node) return;
    
    // 打印缩进
    for (int i = 0; i < depth; i++) {
        printf("  ");
    }
    
    // 打印标签名
    printf("<%s", node->tagName);
    
    // 打印属性
    for (int i = 0; i < node->attributeCount; i++) {
        printf(" %s=\"%s\"", node->attributes[i].key, node->attributes[i].value);
    }
    
    printf(">");
    
    // 如果有样式，打印样式信息
    if (node->styleCount > 0) {
        printf(" [styles: ");
        for (int i = 0; i < node->styleCount; i++) {
            printf("%s:%s", node->styles[i].property, node->styles[i].value);
            if (i < node->styleCount - 1) printf("; ");
        }
        printf("]");
    }
    
    // 如果有直接文本内容，打印文本
    if (node->textContent && strlen(node->textContent) > 0) {
        // 检查是否为纯空白字符
        bool has_content = false;
        for (const char* p = node->textContent; *p; p++) {
            if (*p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') {
                has_content = true;
                break;
            }
        }
        if (has_content) {
            printf(" \"%.50s\"%s", node->textContent, 
                   strlen(node->textContent) > 50 ? "..." : "");
        }
    }
    
    printf("\n");
    
    // 递归打印子节点
    for (int i = 0; i < node->childrenCount; i++) {
        native_node_print(node->children[i], depth + 1);
    }
}

/**
 * 统计节点树中的总节点数
 */
int native_node_count_total(const NativeNode* node) {
    if (!node) return 0;
    
    int count = 1;
    
    for (int i = 0; i < node->childrenCount; i++) {
        count += native_node_count_total(node->children[i]);
    }
    
    return count;
}
