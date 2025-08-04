package top.zhangpy.mycrossframe.model

/**
 * HTML解析结果数据类
 *
 * @param root 解析后的DOM树根节点
 * @param scripts 提取的JavaScript脚本数组
 * @param success 解析是否成功
 * @param errorMessage 错误信息（如果有）
 */
data class ParseResult(
    val root: NativeNode?,
    val scripts: Array<String>,
    val success: Boolean,
    val errorMessage: String?
) {
    override fun equals(other: Any?): Boolean {
        if (this === other) return true
        if (javaClass != other?.javaClass) return false

        other as ParseResult

        if (root != other.root) return false
        if (!scripts.contentEquals(other.scripts)) return false
        if (success != other.success) return false
        if (errorMessage != other.errorMessage) return false

        return true
    }

    override fun hashCode(): Int {
        var result = root?.hashCode() ?: 0
        result = 31 * result + scripts.contentHashCode()
        result = 31 * result + success.hashCode()
        result = 31 * result + (errorMessage?.hashCode() ?: 0)
        return result
    }
}

