#include "html_parser.h"
#include "gumbo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// CSS样式规则结构
typedef struct {
    char* selector;         // CSS选择器
    StylePair* styles;      // 样式属性数组
    int styleCount;         // 样式数量
} StyleRule;

// 样式规则集合
typedef struct {
    StyleRule* rules;       // 规则数组
    int ruleCount;          // 规则数量
    int capacity;           // 数组容量
} StyleRuleSet;

// 创建样式规则集合
static StyleRuleSet* style_rule_set_create() {
    StyleRuleSet* set = (StyleRuleSet*)malloc(sizeof(StyleRuleSet));
    if (!set) return NULL;

    set->rules = NULL;
    set->ruleCount = 0;
    set->capacity = 0;
    return set;
}

// 销毁样式规则集合
static void style_rule_set_destroy(StyleRuleSet* set) {
    if (!set) return;

    for (int i = 0; i < set->ruleCount; i++) {
        free(set->rules[i].selector);
        for (int j = 0; j < set->rules[i].styleCount; j++) {
            free(set->rules[i].styles[j].property);
            free(set->rules[i].styles[j].value);
        }
        free(set->rules[i].styles);
    }
    free(set->rules);
    free(set);
}

// 添加样式规则到集合
static void style_rule_set_add(StyleRuleSet* set, const char* selector, StylePair* styles, int styleCount) {
    if (!set || !selector || !styles) return;

    // 扩展容量
    if (set->ruleCount >= set->capacity) {
        int newCapacity = (set->capacity == 0) ? 4 : (set->capacity * 2);
        StyleRule* newRules = (StyleRule*)realloc(set->rules, newCapacity * sizeof(StyleRule));
        if (!newRules) return;
        set->rules = newRules;
        set->capacity = newCapacity;
    }

    // 添加新规则
    StyleRule* rule = &set->rules[set->ruleCount];
    rule->selector = strdup(selector);
    rule->styles = (StylePair*)malloc(styleCount * sizeof(StylePair));
    rule->styleCount = styleCount;

    // 复制样式
    for (int i = 0; i < styleCount; i++) {
        rule->styles[i].property = strdup(styles[i].property);
        rule->styles[i].value = strdup(styles[i].value);
    }

    set->ruleCount++;
}

// 解析样式声明字符串
static StylePair* parse_style_declarations(const char* declarations, int* styleCount) {
    if (!declarations || !styleCount) return NULL;

    *styleCount = 0;
    StylePair* styles = NULL;
    int capacity = 0;

    // 复制声明字符串用于解析
    char* decl_copy = strdup(declarations);
    if (!decl_copy) return NULL;

    // 按分号分割声明
    char* declaration = strtok(decl_copy, ";");
    while (declaration != NULL) {
        // 跳过前导空白
        while (*declaration == ' ' || *declaration == '\t') declaration++;

        // 查找冒号分隔符
        char* colon = strchr(declaration, ':');
        if (colon) {
            *colon = '\0';  // 分割属性名和值
            char* property = declaration;
            char* value = colon + 1;

            // 移除尾随空白
            char* end = property + strlen(property) - 1;
            while (end > property && (*end == ' ' || *end == '\t')) *end-- = '\0';

            // 跳过值的前导空白
            while (*value == ' ' || *value == '\t') value++;

            // 移除值的尾随空白
            end = value + strlen(value) - 1;
            while (end > value && (*end == ' ' || *end == '\t')) *end-- = '\0';

            // 扩展样式数组
            if (*styleCount >= capacity) {
                capacity = (capacity == 0) ? 4 : (capacity * 2);
                StylePair* newStyles = (StylePair*)realloc(styles, capacity * sizeof(StylePair));
                if (!newStyles) {
                    free(decl_copy);
                    return styles;
                }
                styles = newStyles;
            }

            // 添加样式
            styles[*styleCount].property = strdup(property);
            styles[*styleCount].value = strdup(value);
            (*styleCount)++;
        }

        declaration = strtok(NULL, ";");
    }

    free(decl_copy);
    return styles;
}

// 解析CSS规则字符串
static void parse_css_rules(const char* css, StyleRuleSet* ruleSet) {
    if (!css || !ruleSet) return;

    // 复制CSS字符串
    char* css_copy = strdup(css);
    if (!css_copy) return;

    // 移除CSS注释（简化实现）
    // TODO: 完整的注释移除实现

    // 查找规则（selector { declarations }）
    char* ptr = css_copy;
    while (*ptr) {
        // 跳过空白
        while (*ptr && (*ptr == ' ' || *ptr == '\t' || *ptr == '\n' || *ptr == '\r')) ptr++;
        if (!*ptr) break;

        // 查找选择器结束位置（左大括号）
        char* selector_start = ptr;
        char* brace_open = strchr(ptr, '{');
        if (!brace_open) break;

        // 提取选择器
        *brace_open = '\0';
        char* selector = strdup(selector_start);

        // 移除选择器的前后空白
        char* sel_start = selector;
        while (*sel_start == ' ' || *sel_start == '\t' || *sel_start == '\n' || *sel_start == '\r') sel_start++;
        char* sel_end = selector + strlen(selector) - 1;
        while (sel_end > sel_start && (*sel_end == ' ' || *sel_end == '\t' || *sel_end == '\n' || *sel_end == '\r')) sel_end--;
        *(sel_end + 1) = '\0';

        // 查找声明结束位置（右大括号）
        ptr = brace_open + 1;
        char* brace_close = strchr(ptr, '}');
        if (!brace_close) {
            free(selector);
            break;
        }

        // 提取声明
        *brace_close = '\0';
        char* declarations = ptr;

        // 解析声明并添加规则
        int styleCount = 0;
        StylePair* styles = parse_style_declarations(declarations, &styleCount);
        if (styles && styleCount > 0) {
            // 处理多个选择器（逗号分隔）
            char* sel_copy = strdup(sel_start);
            char* selector_token = strtok(sel_copy, ",");
            while (selector_token != NULL) {
                // 移除单个选择器的前后空白
                while (*selector_token == ' ' || *selector_token == '\t') selector_token++;
                char* token_end = selector_token + strlen(selector_token) - 1;
                while (token_end > selector_token && (*token_end == ' ' || *token_end == '\t')) token_end--;
                *(token_end + 1) = '\0';

                if (strlen(selector_token) > 0) {
                    style_rule_set_add(ruleSet, selector_token, styles, styleCount);
                }

                selector_token = strtok(NULL, ",");
            }
            free(sel_copy);

            // 释放临时样式数组
            for (int i = 0; i < styleCount; i++) {
                free(styles[i].property);
                free(styles[i].value);
            }
            free(styles);
        }

        free(selector);
        ptr = brace_close + 1;
    }

    free(css_copy);
}

// 检查元素是否匹配选择器
static bool element_matches_selector(GumboNode* node, const char* selector) {
    if (!node || !selector || node->type != GUMBO_NODE_ELEMENT) return false;

    GumboElement* element = &node->v.element;

    // 简化实现：仅支持基本选择器（标签、类、ID）
    // 取最后一个选择器部分（处理后代选择器）
    const char* simple_selector = selector;
    const char* space = strrchr(selector, ' ');
    if (space) {
        simple_selector = space + 1;
        while (*simple_selector == ' ' || *simple_selector == '\t') simple_selector++;
    }

    if (simple_selector[0] == '#') {
        // ID选择器
        const char* id = simple_selector + 1;
        GumboAttribute* id_attr = gumbo_get_attribute(&element->attributes, "id");
        return id_attr && strcmp(id_attr->value, id) == 0;
    } else if (simple_selector[0] == '.') {
        // 类选择器
        const char* className = simple_selector + 1;
        GumboAttribute* class_attr = gumbo_get_attribute(&element->attributes, "class");
        if (!class_attr) return false;

        // 检查类名是否在class属性中
        char* class_copy = strdup(class_attr->value);
        char* class_token = strtok(class_copy, " \t");
        bool found = false;
        while (class_token != NULL) {
            if (strcmp(class_token, className) == 0) {
                found = true;
                break;
            }
            class_token = strtok(NULL, " \t");
        }
        free(class_copy);
        return found;
    } else {
        // 标签选择器
        const char* tag_name = gumbo_normalized_tagname(element->tag);
        return tag_name && strcasecmp(tag_name, simple_selector) == 0;
    }
}

// 收集匹配的样式规则并应用到NativeNode
static void apply_matched_styles(NativeNode* native_node, GumboNode* gumbo_node, StyleRuleSet* ruleSet) {
    if (!native_node || !gumbo_node || !ruleSet) return;

    // 收集匹配的样式规则
    for (int i = 0; i < ruleSet->ruleCount; i++) {
        StyleRule* rule = &ruleSet->rules[i];
        if (element_matches_selector(gumbo_node, rule->selector)) {
            // 将规则中的样式添加到节点（后面的规则覆盖前面的）
            for (int j = 0; j < rule->styleCount; j++) {
                native_node_add_style(native_node, rule->styles[j].property, rule->styles[j].value);
            }
        }
    }
}

// 从文档中解析样式规则
static StyleRuleSet* parse_document_style_rules(GumboNode* root) {
    if (!root) return NULL;

    StyleRuleSet* ruleSet = style_rule_set_create();
    if (!ruleSet) return NULL;

    // 递归查找所有style标签
    if (root->type == GUMBO_NODE_ELEMENT) {
        GumboElement* element = &root->v.element;

        // 如果是style标签，解析其内容
        if (element->tag == GUMBO_TAG_STYLE) {
            // 获取style标签的文本内容
            for (unsigned int i = 0; i < element->children.length; i++) {
                GumboNode* child = (GumboNode*)element->children.data[i];
                if (child->type == GUMBO_NODE_TEXT) {
                    GumboText* text_node = &child->v.text;
                    if (text_node->text) {
                        parse_css_rules(text_node->text, ruleSet);
                    }
                }
            }
        }

        // 递归处理子节点
        for (unsigned int i = 0; i < element->children.length; i++) {
            GumboNode* child = (GumboNode*)element->children.data[i];
            StyleRuleSet* childRules = parse_document_style_rules(child);
            if (childRules) {
                // 合并子节点的规则到当前规则集
                for (int j = 0; j < childRules->ruleCount; j++) {
                    StyleRule* rule = &childRules->rules[j];
                    style_rule_set_add(ruleSet, rule->selector, rule->styles, rule->styleCount);
                }
                style_rule_set_destroy(childRules);
            }
        }
    }

    return ruleSet;
}

static void extract_inline_styles(NativeNode* native_node, const char* style_attr) {
    if (!native_node || !style_attr || strlen(style_attr) == 0) return;

    // 复制style字符串用于解析
    char* style_copy = strdup(style_attr);
    if (!style_copy) return;

    // 按分号分割样式声明
    char* declaration = strtok(style_copy, ";");
    while (declaration != NULL) {
        // 跳过前导空白
        while (*declaration == ' ' || *declaration == '\t') declaration++;

        // 查找冒号分隔符
        char* colon = strchr(declaration, ':');
        if (colon) {
            *colon = '\0';  // 分割属性名和值
            char* property = declaration;
            char* value = colon + 1;

            // 移除尾随空白
            char* end = property + strlen(property) - 1;
            while (end > property && (*end == ' ' || *end == '\t')) *end-- = '\0';

            // 跳过值的前导空白
            while (*value == ' ' || *value == '\t') value++;

            // 移除值的尾随空白
            end = value + strlen(value) - 1;
            while (end > value && (*end == ' ' || *end == '\t')) *end-- = '\0';

            // 添加样式
            native_node_add_style(native_node, property, value);
        }

        declaration = strtok(NULL, ";");
    }

    free(style_copy);
}

// 为不同的HTML元素添加默认样式
static void add_default_styles(NativeNode* native_node) {
    if (!native_node || !native_node->tagName) return;

    // 根据HTML标签添加一些基本的默认样式
    if (strcmp(native_node->tagName, "div") == 0) {
        native_node_add_style(native_node, "display", "block");
    } else if (strcmp(native_node->tagName, "p") == 0) {
        native_node_add_style(native_node, "display", "block");
        native_node_add_style(native_node, "margin", "1em 0");
    } else if (strcmp(native_node->tagName, "span") == 0) {
        native_node_add_style(native_node, "display", "inline");
    } else if (strcmp(native_node->tagName, "body") == 0) {
        native_node_add_style(native_node, "margin", "8px");
        native_node_add_style(native_node, "font-family", "serif");
    } else if (strcmp(native_node->tagName, "head") == 0) {
        native_node_add_style(native_node, "display", "none");
    } else if (strcmp(native_node->tagName, "title") == 0) {
        native_node_add_style(native_node, "display", "none");
    } else if (strcmp(native_node->tagName, "script") == 0) {
        native_node_add_style(native_node, "display", "none");
    } else if (strcmp(native_node->tagName, "style") == 0) {
        native_node_add_style(native_node, "display", "none");
    }

    // 检查class属性，如果是"nested"类，添加相应样式
    const char* class_attr = native_node_get_attribute(native_node, "class");
    if (class_attr && strstr(class_attr, "nested")) {
        native_node_add_style(native_node, "border", "1px solid #ccc");
        native_node_add_style(native_node, "margin", "4px");
        native_node_add_style(native_node, "padding", "4px");
        native_node_add_style(native_node, "background", "#f9f9f9");
    }
}

// 将Gumbo节点转换为NativeNode
static NativeNode* gumbo_to_native_node(GumboNode* gumbo_node, StyleRuleSet* ruleSet) {
    if (!gumbo_node) return NULL;

    switch (gumbo_node->type) {
        case GUMBO_NODE_ELEMENT: {
            GumboElement* element = &gumbo_node->v.element;

            // 获取标签名称
            const char* tag_name = gumbo_normalized_tagname(element->tag);
            if (!tag_name) tag_name = "unknown";

            // 创建NativeNode
            NativeNode* native_node = native_node_create(tag_name);
            if (!native_node) return NULL;

            // 添加属性
            for (unsigned int i = 0; i < element->attributes.length; i++) {
                GumboAttribute* attr = (GumboAttribute*)element->attributes.data[i];
                native_node_add_attribute(native_node, attr->name, attr->value);
            }

            // 1. 先应用匹配的CSS样式规则
            apply_matched_styles(native_node, gumbo_node, ruleSet);

            // 2. 解析并应用内联样式（覆盖CSS规则样式，优先级更高）
            const char* style_attr = native_node_get_attribute(native_node, "style");
            if (style_attr) {
                extract_inline_styles(native_node, style_attr);
            }

            // 处理子节点
            for (unsigned int i = 0; i < element->children.length; i++) {
                GumboNode* child_gumbo = (GumboNode*)element->children.data[i];

                if (child_gumbo->type == GUMBO_NODE_TEXT) {
                    // 处理文本节点
                    GumboText* text_node = &child_gumbo->v.text;
                    if (text_node->text && strlen(text_node->text) > 0) {
                        // 检查是否为有意义的文本（非纯空白）
                        bool has_content = false;
                        for (const char* p = text_node->text; *p; p++) {
                            if (*p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') {
                                has_content = true;
                                break;
                            }
                        }

                        if (has_content) {
                            // 如果当前节点还没有文本内容，设置文本
                            if (!native_node->textContent) {
                                native_node_set_text_content(native_node, text_node->text);
                            } else {
                                // 如果已有文本，创建一个文本节点作为子节点
                                NativeNode* text_child = native_node_create("text");
                                if (text_child) {
                                    native_node_set_text_content(text_child, text_node->text);
                                    native_node_add_child(native_node, text_child);
                                }
                            }
                        }
                    }
                } else {
                    // 递归转换子元素节点
                    NativeNode* child_native = gumbo_to_native_node(child_gumbo, ruleSet);
                    if (child_native) {
                        native_node_add_child(native_node, child_native);
                    }
                }
            }

            return native_node;
        }

        case GUMBO_NODE_DOCUMENT: {
            // 处理文档节点，通常直接处理其根元素
            NativeNode* doc_node = native_node_create("document");
            return doc_node;
        }

        case GUMBO_NODE_TEXT: {
            // 独立的文本节点处理
            GumboText* text_node = &gumbo_node->v.text;
            if (text_node->text && strlen(text_node->text) > 0) {
                NativeNode* text_native = native_node_create("text");
                if (text_native) {
                    native_node_set_text_content(text_native, text_node->text);
                }
                return text_native;
            }
            return NULL;
        }

        default:
            return NULL;
    }
}

// 递归提取JavaScript脚本
static void extract_scripts_recursive(NativeNode* node, char*** scripts, int* count, int* capacity) {
    if (!node) return;

    // 如果是script标签，提取其内容
    if (node->tagName && strcmp(node->tagName, "script") == 0) {
        // 检查是否是内联脚本（没有src属性或src为空）
        const char* src = native_node_get_attribute(node, "src");
        if (!src || strlen(src) == 0) {
            // 这是内联脚本
            if (node->textContent && strlen(node->textContent) > 0) {
                // 扩展数组容量
                if (*count >= *capacity) {
                    *capacity = (*capacity == 0) ? 4 : (*capacity * 2);
                    *scripts = (char**)realloc(*scripts, *capacity * sizeof(char*));
                    if (!*scripts) return;
                }

                // 复制脚本内容
                (*scripts)[*count] = strdup(node->textContent);
                (*count)++;
            }
        }
    }

    // 递归处理子节点
    for (int i = 0; i < node->childrenCount; i++) {
        extract_scripts_recursive(node->children[i], scripts, count, capacity);
    }
}

// 实现公共API函数
HtmlParseResult* parse_html(const char* html_content) {
    if (!html_content) {
        return NULL;
    }

    // 分配结果结构
    HtmlParseResult* result = (HtmlParseResult*)malloc(sizeof(HtmlParseResult));
    if (!result) return NULL;

    // 初始化结果
    result->root = NULL;
    result->scripts = NULL;
    result->scriptCount = 0;
    result->success = false;
    result->errorMessage = NULL;

    // 解析HTML
    GumboOutput* output = gumbo_parse(html_content);
    if (!output || !output->root) {
        result->errorMessage = strdup("Failed to parse HTML");
        return result;
    }

    // 解析文档中的样式规则
    StyleRuleSet* ruleSet = parse_document_style_rules(output->root);

    // 转换为NativeNode树（传递样式规则集合）
    result->root = gumbo_to_native_node(output->root, ruleSet);
    if (!result->root) {
        result->errorMessage = strdup("Failed to convert to NativeNode");
        style_rule_set_destroy(ruleSet);
        gumbo_destroy_output(&kGumboDefaultOptions, output);
        return result;
    }

    // 提取JavaScript脚本
    extract_javascript_scripts(result->root, &result->scripts, &result->scriptCount);

    // 设置成功标志
    result->success = true;

    // 清理样式规则集合和Gumbo内存
    style_rule_set_destroy(ruleSet);
    gumbo_destroy_output(&kGumboDefaultOptions, output);

    return result;
}

void html_parse_result_destroy(HtmlParseResult* result) {
    if (!result) return;

    // 释放NativeNode树
    if (result->root) {
        native_node_destroy(result->root);
    }

    // 释放脚本数组
    if (result->scripts) {
        for (int i = 0; i < result->scriptCount; i++) {
            free(result->scripts[i]);
        }
        free(result->scripts);
    }

    // 释放错误信息
    if (result->errorMessage) {
        free(result->errorMessage);
    }

    // 释放结果结构本身
    free(result);
}

void extract_javascript_scripts(NativeNode* node, char*** scripts, int* count) {
    if (!node || !scripts || !count) return;

    *scripts = NULL;
    *count = 0;
    int capacity = 0;

    extract_scripts_recursive(node, scripts, count, &capacity);
}

// JSON转义字符串
static char* json_escape_string(const char* str) {
    if (!str) return strdup("null");

    // 计算需要的缓冲区大小
    int len = strlen(str);
    int escaped_len = len * 2 + 3; // 最坏情况：每个字符都需要转义，加上引号
    char* escaped = (char*)malloc(escaped_len);
    if (!escaped) return NULL;

    char* out = escaped;
    *out++ = '"';

    for (const char* in = str; *in; in++) {
        switch (*in) {
            case '"':
                *out++ = '\\';
                *out++ = '"';
                break;
            case '\\':
                *out++ = '\\';
                *out++ = '\\';
                break;
            case '\n':
                *out++ = '\\';
                *out++ = 'n';
                break;
            case '\r':
                *out++ = '\\';
                *out++ = 'r';
                break;
            case '\t':
                *out++ = '\\';
                *out++ = 't';
                break;
            default:
                *out++ = *in;
                break;
        }
    }

    *out++ = '"';
    *out = '\0';

    return escaped;
}

char* native_node_to_json(const NativeNode* node) {
    if (!node) return strdup("null");

    // 使用动态字符串构建JSON
    char* json = (char*)malloc(4096);
    if (!json) return NULL;

    strcpy(json, "{");

    // tagName
    char* escaped_tag = json_escape_string(node->tagName);
    sprintf(json + strlen(json), "\"tagName\":%s,", escaped_tag);
    free(escaped_tag);

    // attributes
    strcat(json, "\"attributes\":{");
    for (int i = 0; i < node->attributeCount; i++) {
        if (i > 0) strcat(json, ",");
        char* escaped_key = json_escape_string(node->attributes[i].key);
        char* escaped_value = json_escape_string(node->attributes[i].value);
        sprintf(json + strlen(json), "%s:%s", escaped_key, escaped_value);
        free(escaped_key);
        free(escaped_value);
    }
    strcat(json, "},");

    // style
    strcat(json, "\"style\":{");
    for (int i = 0; i < node->styleCount; i++) {
        if (i > 0) strcat(json, ",");
        char* escaped_prop = json_escape_string(node->styles[i].property);
        char* escaped_value = json_escape_string(node->styles[i].value);
        sprintf(json + strlen(json), "%s:%s", escaped_prop, escaped_value);
        free(escaped_prop);
        free(escaped_value);
    }
    strcat(json, "},");

    // textContent
    char* escaped_text = json_escape_string(node->textContent);
    sprintf(json + strlen(json), "\"textContent\":%s,", escaped_text);
    free(escaped_text);

    // children
    strcat(json, "\"children\":[");
    for (int i = 0; i < node->childrenCount; i++) {
        if (i > 0) strcat(json, ",");
        char* child_json = native_node_to_json(node->children[i]);
        strcat(json, child_json);
        free(child_json);
    }
    strcat(json, "]");

    strcat(json, "}");

    return json;
}

char* scripts_to_json(char** scripts, int count) {
    if (!scripts || count == 0) return strdup("[]");

    char* json = (char*)malloc(4096 * count);
    if (!json) return NULL;

    strcpy(json, "[");

    for (int i = 0; i < count; i++) {
        if (i > 0) strcat(json, ",");
        char* escaped_script = json_escape_string(scripts[i]);
        strcat(json, escaped_script);
        free(escaped_script);
    }

    strcat(json, "]");

    return json;
}
