#include <jni.h>
#include <string>
#include "parser/html_parser.h"
#include <stdlib.h>

typedef struct {
    char* nativeNodeJson;  // NativeNode树的JSON字符串
    char* scriptsJson;     // JavaScript脚本数组的JSON字符串
    bool success;          // 解析是否成功
    char* errorMessage;    // 错误信息
} JniParseResult;

/**
 * 递归转换NativeNode为Java对象
 */
static jobject convertNativeNodeToJava(JNIEnv *env, const NativeNode* node) {
    if (!node) return NULL;

    // 找到NativeNode类
    jclass nativeNodeClass = env->FindClass("top/zhangpy/mycrossframe/model/NativeNode");
    if (!nativeNodeClass) return NULL;

    // 获取构造函数
    jmethodID constructor = env->GetMethodID(nativeNodeClass, "<init>",
                                                "(Ljava/lang/String;Ljava/util/Map;Ljava/util/Map;Ljava/lang/String;Ljava/util/List;)V");
    if (!constructor) return NULL;

    // 创建tagName
    jstring tagName = env->NewStringUTF(node->tagName ? node->tagName : "");

    // 创建attributes Map
    jclass hashMapClass = env->FindClass("java/util/HashMap");
    jmethodID hashMapConstructor = env->GetMethodID(hashMapClass, "<init>", "()V");
    jmethodID putMethod = env->GetMethodID(hashMapClass, "put",
                                              "(Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;");

    jobject attributesMap = env->NewObject(hashMapClass, hashMapConstructor);
    for (int i = 0; i < node->attributeCount; i++) {
        jstring key = env->NewStringUTF(node->attributes[i].key);
        jstring value = env->NewStringUTF(node->attributes[i].value);
        env->CallObjectMethod(attributesMap, putMethod, key, value);
        env->DeleteLocalRef(key);
        env->DeleteLocalRef(value);
    }

    // 创建style Map
    jobject styleMap = env->NewObject(hashMapClass, hashMapConstructor);
    for (int i = 0; i < node->styleCount; i++) {
        jstring key = env->NewStringUTF(node->styles[i].property);
        jstring value = env->NewStringUTF(node->styles[i].value);
        env->CallObjectMethod(styleMap, putMethod, key, value);
        env->DeleteLocalRef(key);
        env->DeleteLocalRef(value);
    }

    // 创建textContent
    jstring textContent = node->textContent ?
                          env->NewStringUTF(node->textContent) : NULL;

    // 创建children List
    jclass arrayListClass = env->FindClass("java/util/ArrayList");
    jmethodID arrayListConstructor = env->GetMethodID(arrayListClass, "<init>", "()V");
    jmethodID addMethod = env->GetMethodID(arrayListClass, "add", "(Ljava/lang/Object;)Z");

    jobject childrenList = env->NewObject(arrayListClass, arrayListConstructor);
    for (int i = 0; i < node->childrenCount; i++) {
        jobject childObj = convertNativeNodeToJava(env, node->children[i]);
        if (childObj) {
            env->CallBooleanMethod(childrenList, addMethod, childObj);
            env->DeleteLocalRef(childObj);
        }
    }

    // 创建NativeNode对象
    jobject nativeNodeObj = env->NewObject(nativeNodeClass, constructor,
                                              tagName, attributesMap, styleMap, textContent, childrenList);

    // 清理本地引用
    env->DeleteLocalRef(tagName);
    env->DeleteLocalRef(attributesMap);
    env->DeleteLocalRef(styleMap);
    if (textContent) env->DeleteLocalRef(textContent);
    env->DeleteLocalRef(childrenList);

    return nativeNodeObj;
}

extern "C" JNIEXPORT jstring JNICALL

/**
 * 解析结果结构，用于JNI返回
 */

Java_top_zhangpy_mycrossframe_MainActivity_stringFromJNI(
        JNIEnv* env,
        jobject /* this */) {
    std::string hello = "Hello from C++";
    return env->NewStringUTF(hello.c_str());
}

/**
 * JNI函数：解析HTML字符串
 *
 * @param env JNI环境
 * @param thiz Java对象实例
 * @param htmlContent HTML字符串
 * @return 包含解析结果的jobject
 */
extern "C"
JNIEXPORT jobject JNICALL
Java_top_zhangpy_mycrossframe_core_parser_HtmlParser_parseHtml(JNIEnv *env, jobject thiz, jstring htmlContent) {
    // 获取HTML字符串
    const char *html_str = env->GetStringUTFChars(htmlContent, NULL);
    if (!html_str) {
        return NULL;
    }

    // 解析HTML
    HtmlParseResult* result = parse_html(html_str);

    // 释放HTML字符串
    env->ReleaseStringUTFChars(htmlContent, html_str);

    if (!result) {
        return NULL;
    }

    // 创建Java对象来返回结果
    jclass resultClass = env->FindClass("top/zhangpy/mycrossframe/model/ParseResult");
    if (!resultClass) {
        html_parse_result_destroy(result);
        return NULL;
    }

    // 获取构造函数
    jmethodID constructor = env->GetMethodID(resultClass, "<init>",
                                                "(Ltop/zhangpy/mycrossframe/model/NativeNode;[Ljava/lang/String;ZLjava/lang/String;)V");
    if (!constructor) {
        html_parse_result_destroy(result);
        return NULL;
    }

    // 创建返回值
    jobject nativeNodeObj = NULL;
    jobjectArray scriptsArray = NULL;
    jboolean success = result->success ? JNI_TRUE : JNI_FALSE;
    jstring errorMsg = NULL;

    if (result->success && result->root) {
        // 转换NativeNode为Java对象
        nativeNodeObj = convertNativeNodeToJava(env, result->root);

        // 转换脚本数组
        if (result->scriptCount > 0) {
            jclass stringClass = env->FindClass("java/lang/String");
            scriptsArray = env->NewObjectArray(result->scriptCount, stringClass, NULL);

            for (int i = 0; i < result->scriptCount; i++) {
                jstring scriptStr = env->NewStringUTF(result->scripts[i]);
                env->SetObjectArrayElement(scriptsArray, i, scriptStr);
                env->DeleteLocalRef(scriptStr);
            }
        } else {
            // 创建空数组
            jclass stringClass = env->FindClass("java/lang/String");
            scriptsArray = env->NewObjectArray(0, stringClass, NULL);
        }
    }

    if (result->errorMessage) {
        errorMsg = env->NewStringUTF(result->errorMessage);
    }

    // 创建ParseResult对象
    jobject parseResult = env->NewObject(resultClass, constructor,
                                            nativeNodeObj, scriptsArray, success, errorMsg);

    // 清理资源
    html_parse_result_destroy(result);

    return parseResult;
}

/**
 * JNI函数：获取库版本信息
 */
extern "C"
JNIEXPORT jstring JNICALL
Java_top_zhangpy_mycrossframe_core_parser_HtmlParser_getVersion(JNIEnv *env, jobject thiz) {
    return env->NewStringUTF("GumboParser-Android-Native v1.0.0");
}