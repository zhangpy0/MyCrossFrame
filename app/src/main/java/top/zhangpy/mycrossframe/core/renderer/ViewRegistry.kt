package top.zhangpy.mycrossframe.core.renderer

import android.R.attr.tag
import android.content.Context
import android.view.View
import top.zhangpy.mycrossframe.model.NativeNode
import java.util.concurrent.ConcurrentHashMap

// ViewRegistry.kt
object ViewRegistry {
    private val viewFactories = ConcurrentHashMap<String, (Context) -> View>()
    private val styleAppliers = ConcurrentHashMap<String, (View, Map<String, String>) -> Unit>()
    private val attributeAppliers = ConcurrentHashMap<String, (View, NativeNode) -> Unit>()
    private val isChildViewRenders = ConcurrentHashMap<String, Boolean>()

    fun register(
        tag: String,
        viewFactory: (Context) -> View,
        styleApplier: (View, Map<String, String>) -> Unit = { _, _ -> },
        attributeApplier: (View, NativeNode) -> Unit = { _, _ -> },
        isChildViewRender: Boolean = false
    ) {
        viewFactories[tag] = viewFactory
        styleAppliers[tag] = styleApplier
        attributeAppliers[tag] = attributeApplier
        isChildViewRenders[tag] = isChildViewRender
    }

    fun getViewFactory(tag: String): ((Context) -> View)? = viewFactories[tag]
    fun getStyleApplier(tag: String): ((View, Map<String, String>) -> Unit)? = styleAppliers[tag]
    fun getAttributeApplier(tag: String): ((View, NativeNode) -> Unit)? = attributeAppliers[tag]
    fun getIsChildViewRender(tag: String): Boolean = isChildViewRenders[tag] ?: true
}