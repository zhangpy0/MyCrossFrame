package top.zhangpy.mycrossframe.ui

// ListView.kt
import android.R.attr.data
import android.content.Context
import android.graphics.Rect
import android.util.AttributeSet
import android.view.View
import android.view.ViewGroup
import android.widget.ImageView
import android.widget.TextView
import androidx.recyclerview.widget.LinearLayoutManager
import androidx.recyclerview.widget.RecyclerView
import com.bumptech.glide.Glide
import top.zhangpy.mycrossframe.core.renderer.NativeViewRenderer
import top.zhangpy.mycrossframe.model.NativeNode


/*
<script>
    var data = [
        { title: {'textContent': 'Item 1',style:{},attributes:{}}, image: attributes:{'src':"https://example.com/image1.jpg"} },
        { title: {'textContent': 'Item 2',style:{},attributes:{}}, image: attributes:{'src':"https://example.com/image2.jpg"} },
    ];
</script>

<body>
<listing id="myList" direction="column" itemSpacing="10" data="data">
    <div>
        <p bind="title"></p>
        <img bind="image" />
    </div>
</listing>
</body>


NativeNode(tagName=body, attributes={}, style={}, textContent=null, children=[NativeNode(tagName=listing, attributes={data=data, itemspacing=10, id=myList, direction=column}, style={}, textContent=null, children=[NativeNode(tagName=div, attributes={}, style={}, textContent=null, children=[NativeNode(tagName=p, attributes={bind=title}, style={}, textContent=null, children=[]), NativeNode(tagName=img, attributes={bind=image}, style={}, textContent=null, children=[])])])
 */
class ListView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null,
    defStyleAttr: Int = 0
) : RecyclerView(context, attrs, defStyleAttr) {

    // 列表方向：row(水平) 或 column(垂直)
    var direction: String = "column"
        set(value) {
            field = value
            layoutManager = when (value) {
                "row" -> LinearLayoutManager(context, HORIZONTAL, false)
                else -> LinearLayoutManager(context, VERTICAL, false)
            }
        }

    // 列表项间距
    var itemSpacing: Int = 0
        set(value) {
            field = value
            addItemDecoration(object : ItemDecoration() {
                override fun getItemOffsets(outRect: Rect, view: View, parent: RecyclerView, state: RecyclerView.State) {
                    outRect.set(0, itemSpacing, 0, itemSpacing)
                }
            })
        }

    // 设置数据源和模板
    fun setData(template: NativeNode, data: List<Map<String, Any>>, renderer: NativeViewRenderer) {
        adapter = ListAdapter(context, template, data, renderer)
    }

    // 事件回调
    var onJsEvent: (String) -> Unit = {}
}

private class ListAdapter(
    private val context: Context,
    private val template: NativeNode,
    private val data: List<Map<String, Any>>,
    private val parentRenderer: NativeViewRenderer
) : RecyclerView.Adapter<ListAdapter.ViewHolder>() {

    class ViewHolder(val view: View) : RecyclerView.ViewHolder(view)

    override fun onCreateViewHolder(parent: ViewGroup, viewType: Int): ViewHolder {
        return ViewHolder(renderTemplate(parent.context))
    }

    override fun onBindViewHolder(holder: ViewHolder, position: Int) {
        bindDataToView(holder.view, data[position])
    }

    override fun getItemCount(): Int = data.size

    private fun renderTemplate(context: Context): View {
        return parentRenderer.render(template)
    }

    private fun bindDataToView(view: View, itemData: Map<String, Any>) {
        // 递归绑定数据到视图树
        if (view is ViewGroup) {
            for (i in 0 until view.childCount) {
                bindDataToView(view.getChildAt(i), itemData)
            }
        }

        // 获取绑定标记
        val bindKey = view.tag as? String ?: return

        // 获取绑定数据
        val bindingData = itemData[bindKey] as? Map<String, Any> ?: return

        // 应用绑定数据
        applyBindingData(view, bindingData)
    }

    private fun applyBindingData(view: View, bindingData: Map<String, Any>) {
        // 1. 应用样式
        (bindingData["style"] as? Map<String, String>)?.let { style ->
            parentRenderer.applyStyles(view, createStyleNode(style))
        }

        // 2. 应用属性
        (bindingData["attributes"] as? Map<String, String>)?.let { attributes ->
            attributes.forEach { (key, value) ->
                when (key) {
                    "src" -> if (view is ImageView) {
                        Glide.with(context).load(value).into(view)
                    }
                    // 可添加其他属性处理
                }
            }
        }

        // 3. 应用文本内容
        if (view is TextView) {
            view.text = (bindingData["textContent"] as? String) ?: ""
        }
    }

    private fun createStyleNode(style: Map<String, String>): NativeNode {
        return NativeNode(
            tagName = "style_node",
            attributes = mutableMapOf(),
            style = style.toMutableMap(),
            textContent = null,
            children = mutableListOf()
        )
    }
}

// NativeNode 深拷贝扩展
fun NativeNode.deepCopy(): NativeNode {
    return NativeNode(
        tagName = this.tagName,
        attributes = this.attributes.toMutableMap(),
        style = this.style.toMutableMap(),
        textContent = this.textContent,
        children = this.children.map { it.deepCopy() }.toMutableList()
    )
}