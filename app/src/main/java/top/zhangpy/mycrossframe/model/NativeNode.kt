package top.zhangpy.mycrossframe.model


/**
 * 一个表示HTML元素的简化、自定义的数据结构。
 * 它存储了渲染原生视图所需的所有信息，包括标签名、属性、文本内容以及最重要的"计算后样式"。
 *
 * @param tagName HTML标签名, e.g., "div", "p", "img".
 * @param attributes 元素的HTML属性Map, e.g., "id", "src", "onclick".
 * @param style 一个Map，存储了所有应用到此节点上的最终CSS属性和值。
 * @param textContent 仅包含此节点直接拥有的文本，不包括其子节点的文本。
 * @param children 一个包含所有子节点的列表。
 */
data class NativeNode(
    val tagName: String,
    val attributes: MutableMap<String, String>,
    var style: MutableMap<String, String>,
    var textContent: String?,
    val children: MutableList<NativeNode>
) {
    /**
     * 根据ID查找子节点
     */
    fun findNodeById(id: String): NativeNode? {
        if (attributes["id"] == id) {
            return this
        }
        for (child in children) {
            val found = child.findNodeById(id)
            if (found != null) {
                return found
            }
        }
        return null
    }

    /**
     * 根据标签名查找子节点
     */
    fun findNodesByTagName(tagName: String): List<NativeNode> {
        val result = mutableListOf<NativeNode>()
        if (this.tagName == tagName) {
            result.add(this)
        }
        for (child in children) {
            result.addAll(child.findNodesByTagName(tagName))
        }
        return result
    }

    fun findNodeOfBody(): NativeNode? {
        if (tagName.equals("body", ignoreCase = true)) {
            return this
        }
        for (child in children) {
            val found = child.findNodeOfBody()
            if (found != null) {
                return found
            }
        }
        return null
    }

    /**
     * 根据class属性查找子节点
     */
    fun findNodesByClassName(className: String): List<NativeNode> {
        val result = mutableListOf<NativeNode>()
        val classAttr = attributes["class"]
        if (classAttr != null && classAttr.split(" ").contains(className)) {
            result.add(this)
        }
        for (child in children) {
            result.addAll(child.findNodesByClassName(className))
        }
        return result
    }

    /**
     * 获取节点的完整文本内容（包括子节点）
     */
    fun getAllTextContent(): String {
        val sb = StringBuilder()
        if (textContent != null) {
            sb.append(textContent)
        }
        for (child in children) {
            sb.append(child.getAllTextContent())
        }
        return sb.toString()
    }

    /**
     * 统计节点树中的总节点数
     */
    fun countTotalNodes(): Int {
        var count = 1
        for (child in children) {
            count += child.countTotalNodes()
        }
        return count
    }

    fun resetTextContent() {
        if (tagName != "p") {
            textContent = null
        }
        for (child in children) {
            child.resetTextContent()
        }
    }

    companion object {
        fun parse(str: String): NativeNode? {
            val regex = Regex("""NativeNode\(tagName=(.*?), attributes=(\{.*?\}), style=(\{.*?\}), textContent=(.*?), children=(\[.*?\])\)""")
            val match = regex.find(str) ?: return null
            val (tagName, attributesStr, styleStr, textContent, childrenStr) = match.destructured

            fun parseMap(mapStr: String): Map<String, String> {
                if (mapStr == "{}") return emptyMap()
                return mapStr.removePrefix("{").removeSuffix("}")
                    .split(", ")
                    .mapNotNull {
                        val parts = it.split("=")
                        if (parts.size == 2) parts[0] to parts[1] else null
                    }.toMap()
            }

            // children 只做空列表处理，复杂结构需递归解析
            val children = if (childrenStr == "[]") emptyList() else listOf<NativeNode>()

            return NativeNode(
                tagName = tagName,
                attributes = parseMap(attributesStr) as MutableMap<String, String>,
                style = parseMap(styleStr) as MutableMap<String, String>,
                textContent = if (textContent == "null") null else textContent,
                children = children as MutableList<NativeNode>
            )
        }

        fun parse(data: Map<String, Any>): NativeNode {
            val tagName = data["tagName"] as? String ?: "div"
            val attributes = (data["attributes"] as? Map<String, String>)?.toMutableMap() ?: mutableMapOf()
            val style = (data["style"] as? Map<String, String>)?.toMutableMap() ?: mutableMapOf()
            val textContent = data["textContent"] as? String
            val children = (data["children"] as? List<Map<String, Any>>)?.map { parse(it) }?.toMutableList() ?: mutableListOf()

            return NativeNode(
                tagName = tagName,
                attributes = attributes,
                style = style,
                textContent = textContent,
                children = children
            )
        }
    }
}

