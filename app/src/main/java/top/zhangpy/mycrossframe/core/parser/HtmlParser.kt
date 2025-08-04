package top.zhangpy.mycrossframe.core.parser

import top.zhangpy.mycrossframe.model.NativeNode
import top.zhangpy.mycrossframe.model.ParseResult

/**
 * HTML解析器的Android接口类
 * 负责调用Native C库解析HTML并返回NativeNode树和JavaScript脚本
 */
class HtmlParser {

    companion object {
        // 加载native库
        init {
            System.loadLibrary("mycrossframe")
        }
    }

    /**
     * 解析HTML字符串，返回NativeNode树和内联JavaScript脚本
     *
     * @param htmlContent HTML字符串内容
     * @return ParseResult 包含解析结果的对象
     */
    external fun parseHtml(htmlContent: String): ParseResult?

    /**
     * 获取解析器版本信息
     *
     * @return 版本字符串
     */
    external fun getVersion(): String

    /**
     * 便捷方法：只解析HTML并返回根节点
     *
     * @param htmlContent HTML字符串内容
     * @return NativeNode 根节点，解析失败时返回null
     */
    fun parseHtmlToNode(htmlContent: String): NativeNode? {
        val result = parseHtml(htmlContent)
        return if (result?.success == true) result.root else null
    }

    /**
     * 便捷方法：只提取HTML中的JavaScript脚本
     *
     * @param htmlContent HTML字符串内容
     * @return 脚本数组，解析失败时返回空数组
     */
    fun extractScripts(htmlContent: String): Array<String> {
        val result = parseHtml(htmlContent)
        return if (result?.success == true) result.scripts else emptyArray()
    }

    /**
     * 解析HTML并打印调试信息
     *
     * @param htmlContent HTML字符串内容
     * @param printTree 是否打印DOM树结构
     * @return ParseResult 解析结果
     */
    fun parseWithDebug(htmlContent: String, printTree: Boolean = true): ParseResult? {
        val startTime = System.currentTimeMillis()
        val result = parseHtml(htmlContent)
        val endTime = System.currentTimeMillis()

        println("=== HTML解析结果 ===")
        println("解析用时: ${endTime - startTime}ms")

        if (result != null) {
            if (result.success && result.root != null) {
                println("解析成功！")
                println("DOM树节点总数: ${result.root.countTotalNodes()}")
                println("提取的JavaScript脚本数量: ${result.scripts.size}")

                if (result.scripts.isNotEmpty()) {
                    println("JavaScript脚本:")
                    result.scripts.forEachIndexed { index, script ->
                        println("  脚本 ${index + 1}: ${script.take(100)}${if (script.length > 100) "..." else ""}")
                    }
                }

                if (printTree) {
                    println("\n=== DOM树结构 ===")
                    printNodeTree(result.root, 0)
                }
            } else {
                println("解析失败: ${result.errorMessage}")
            }
        } else {
            println("解析返回null结果")
        }

        return result
    }

    /**
     * 递归打印节点树结构（用于调试）
     */
    private fun printNodeTree(node: NativeNode, depth: Int) {
        val indent = "  ".repeat(depth)
        println("$indent<${node.tagName}${if (node.attributes.isNotEmpty()) " " + node.attributes.entries.joinToString(" ") { "${it.key}=\"${it.value}\"" } else ""}>")

        if (node.textContent != null && node.textContent!!.trim().isNotEmpty()) {
            println("$indent  Text: \"${node.textContent!!.trim()}\"")
        }

        if (node.style.isNotEmpty()) {
            println("$indent  Styles: ${node.style.entries.joinToString("; ") { "${it.key}: ${it.value}" }}")
        }

        for (child in node.children) {
            printNodeTree(child, depth + 1)
        }
    }
}
