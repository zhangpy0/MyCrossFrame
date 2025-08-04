package top.zhangpy.mycrossframe.core.register

import android.R.attr.data
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.GlobalScope
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import top.zhangpy.mycrossframe.core.engine.HtmlOrchestrator
import top.zhangpy.mycrossframe.core.engine.V8Engine
import top.zhangpy.mycrossframe.core.renderer.NativeViewRenderer
import top.zhangpy.mycrossframe.core.renderer.ViewRegistry
import top.zhangpy.mycrossframe.ui.ListView

object ListViewRegister {
    // 在应用初始化时注册
    fun registerListViewComponents(v8Engine: V8Engine, nativeViewRenderer: NativeViewRenderer) {
        ViewRegistry.register(
            tag = "listing", // 使用 <listing> 标签
            viewFactory = { context -> ListView(context) },
            styleApplier = { view, style ->
                view as ListView
                // 处理特定样式
                style["direction"]?.let {
                    view.direction = it
                }
                style["item-spacing"]?.removeSuffix("px")?.toIntOrNull()?.let {
                    view.itemSpacing = it
                }
            },
            attributeApplier = { view, node ->
                view as ListView
                // 1. 设置方向
                node.attributes["direction"]?.let {
                    view.direction = it
                }

                // 2. 设置间距
                node.attributes["itemSpacing"]?.toIntOrNull()?.let {
                    view.itemSpacing = it
                }

                // 3. 获取数据和模板，并设置数据
               // 使用协程替换 Handler.post
               GlobalScope.launch {
                   val data = withContext(HtmlOrchestrator.v8Dispatcher) {
                       resolveData(node.attributes["data"], v8Engine)
                   }
                   val template = node.children.firstOrNull()
                   if (template != null && data != null) {
                       withContext(Dispatchers.Main) {
                           view.setData(template, data, nativeViewRenderer)
                       }
                   }
               }
            },
            isChildViewRender = false
        )
    }

    // 解析数据（实际实现需根据上下文获取数据）
    private fun resolveData(dataRef: String?, v8Engine: V8Engine): List<Map<String, Any>>? {
        if (dataRef.isNullOrEmpty()) {
            return null
        } else {
            val data = v8Engine.getJsArray(dataRef)
            return if (data is List<*>) {
                data.filterIsInstance<Map<String, Any>>()
            } else {
                null
            }
        }
    }
}