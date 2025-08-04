package top.zhangpy.mycrossframe.core.engine

import android.content.Context
import android.os.Handler
import android.os.HandlerThread
import android.util.Log
import android.view.View
import android.view.ViewGroup
import com.eclipsesource.v8.V8
import com.eclipsesource.v8.V8Object
import kotlinx.coroutines.CoroutineDispatcher
import top.zhangpy.mycrossframe.core.parser.HtmlParser
import top.zhangpy.mycrossframe.core.renderer.NativeViewRenderer
import top.zhangpy.mycrossframe.model.NativeNode

import java.util.concurrent.ConcurrentHashMap
import java.util.concurrent.atomic.AtomicReference

class HtmlOrchestrator(private val context: Context, private val container: ViewGroup) {

    companion object {
        val v8Thread = HandlerThread("V8Thread").apply { start() }
        val v8Handler = Handler(v8Thread.looper)
        val v8Dispatcher : CoroutineDispatcher = object : CoroutineDispatcher() {
            override fun dispatch(context: kotlin.coroutines.CoroutineContext, block: Runnable) {
                v8Handler.post(block)
            }
        }
    }

    private lateinit var v8Engine : V8Engine

    // 使用原子引用确保线程安全
    private val rootNode = AtomicReference<NativeNode?>()
    private val viewIdMap = ConcurrentHashMap<String, View>()

    val parser = HtmlParser()

    private lateinit var renderer : NativeViewRenderer

    // 确保所有V8操作在同一个线程
    private val v8Runtime: V8?
        get() = v8Engine.v8Runtime

    init {
        // 确保V8引擎在V8Thread线程初始化
        v8Handler.post {
            v8Engine = V8Engine()
            v8Engine.setConsoleCallback(V8Engine.ConsoleCallback())
            renderer = NativeViewRenderer(context, viewIdMap, v8Engine) { jsCode ->
                v8Handler.post { v8Engine.execute(jsCode) }
            }
        }
    }

    fun render(html: String, jsData: String?) {
        v8Handler.post {
            try {
                jsData?.let { v8Engine.execute("var viewData = $it;") }
                Log.d("HtmlOrchestrator", "Rendering HTML")
                val parseRes = parser.parseHtml(html)
                rootNode.set(parseRes?.root?.findNodeOfBody().apply { this!!.resetTextContent() })
                Log.d("HtmlOrchestrator", "Parsed root node: ${rootNode.get()?.tagName}")
                parseRes?.scripts?.forEach { script ->
                    v8Engine.execute(script)
                }
                Log.d("HtmlOrchestrator", "Scripts extracted and executed")
                registerDomApi(rootNode.get()!!)
                Log.d("HtmlOrchestrator", "DOM API registered")
                triggerRenderOnMainThread()
                Log.d("HtmlOrchestrator", "Render triggered on main thread")
            } catch (e: Exception) {
                e.printStackTrace()
            }
        }
    }

    private fun triggerRenderOnMainThread() {
        Handler(context.mainLooper).post {
            val nodeToRender = rootNode.get() ?: return@post
            Log.d("HtmlOrchestrator", "Triggering render on main thread with root node: ${nodeToRender.tagName}")
            viewIdMap.clear()
            container.removeAllViews()
            Log.d("HtmlOrchestrator", "Cleared previous views from container")
            Log.d("HtmlOrchestrator", nodeToRender.toString())
            container.addView(renderer.render(nodeToRender))
            Log.d("HtmlOrchestrator", "Render triggered on main thread with root node: ${nodeToRender.tagName}")
        }
    }

    private fun registerDomApi(rootNode: NativeNode) {
        v8Handler.post {
            try {
                // 创建渲染回调
                val renderCallback: () -> Unit = { triggerRenderOnMainThread() }
                // 确保在V8Thread线程创建和注册对象
                val jsDocument = JSDocument(v8Engine, rootNode, renderCallback)
                val v8Document = V8Object(v8Runtime).apply {
                    registerJavaMethod(jsDocument, "getElementById", "getElementById", arrayOf(String::class.java))
                }

                v8Engine.registerJavaObject("document", v8Document)
                v8Document.release() // 及时释放资源

                // 注册updateView方法
                v8Engine.registerJavaMethod("updateView") { _, _ ->
                    // 接到JS的重绘指令后，在主线程上使用已修改的node树重新渲染
                    triggerRenderOnMainThread()
                }
            } catch (e: Exception) {
                e.printStackTrace()
            }
        }
    }

    fun destroy() {
        v8Handler.post {
            v8Engine.cleanup()
            v8Thread.quitSafely()
        }
    }
}