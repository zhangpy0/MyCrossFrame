#ifndef NATIVE_NODE_H
#define NATIVE_NODE_H

#include <stdbool.h>

/**
 * 一个表示HTML元素的简化、自定义的数据结构。
 * 它存储了渲染原生视图所需的所有信息，包括标签名、属性、文本内容以及最重要的"计算后样式"。
 * 这是类似于Kotlin NativeNode数据类的C语言实现。
 */

/**
 * 属性键值对结构
 */
typedef struct {
    char* key;      // 属性名，如 "id", "class", "src" 等
    char* value;    // 属性值
} AttributePair;

/**
 * 样式键值对结构
 */
typedef struct {
    char* property; // CSS属性名，如 "color", "font-size" 等
    char* value;    // CSS属性值
} StylePair;

/**
 * 前向声明，允许递归引用
 */
typedef struct NativeNode NativeNode;

/**
 * 原生节点结构，模拟Kotlin的NativeNode数据类
 */
struct NativeNode {
    char* tagName;                  // HTML标签名, e.g., "div", "p", "img"
    
    AttributePair* attributes;      // 元素的HTML属性数组
    int attributeCount;             // 属性数量
    
    StylePair* styles;              // 存储所有应用到此节点上的最终CSS属性和值的数组
    int styleCount;                 // 样式数量
    
    char* textContent;              // 仅包含此节点直接拥有的文本，不包括其子节点的文本
    
    NativeNode** children;          // 包含所有子节点的数组
    int childrenCount;              // 子节点数量
};

/**
 * 创建一个新的NativeNode
 */
NativeNode* native_node_create(const char* tagName);

/**
 * 销毁NativeNode及其所有子节点，释放内存
 */
void native_node_destroy(NativeNode* node);

/**
 * 添加属性到节点
 */
bool native_node_add_attribute(NativeNode* node, const char* key, const char* value);

/**
 * 添加样式到节点
 */
bool native_node_add_style(NativeNode* node, const char* property, const char* value);

/**
 * 设置节点的文本内容
 */
bool native_node_set_text_content(NativeNode* node, const char* text);

/**
 * 添加子节点
 */
bool native_node_add_child(NativeNode* parent, NativeNode* child);

/**
 * 获取属性值
 */
const char* native_node_get_attribute(const NativeNode* node, const char* key);

/**
 * 获取样式值
 */
const char* native_node_get_style(const NativeNode* node, const char* property);

/**
 * 打印节点树结构（用于调试）
 */
void native_node_print(const NativeNode* node, int depth);

/**
 * 统计节点树中的总节点数
 */
int native_node_count_total(const NativeNode* node);

#endif // NATIVE_NODE_H
