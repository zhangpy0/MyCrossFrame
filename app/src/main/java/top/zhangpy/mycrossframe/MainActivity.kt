package top.zhangpy.mycrossframe

import android.graphics.Color
import androidx.appcompat.app.AppCompatActivity
import android.os.Bundle
import android.util.Base64
import android.util.Log
import android.view.View
import android.widget.TextView
import com.google.android.flexbox.FlexboxLayout
import top.zhangpy.mycrossframe.core.engine.HtmlOrchestrator

class MainActivity : AppCompatActivity() {

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
//        binding.sampleText.text = stringFromJNI()
        window.statusBarColor = Color.TRANSPARENT
        window.decorView.systemUiVisibility = View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR
        val rootView = FlexboxLayout(this).apply {
            id = View.generateViewId()
            setBackgroundColor(Color.WHITE)
            layoutParams = FlexboxLayout.LayoutParams(
                FlexboxLayout.LayoutParams.MATCH_PARENT,
                FlexboxLayout.LayoutParams.MATCH_PARENT
            ).apply {
                setMargins(0, 0, 0, 0)
            }
        }
        rootView.fitsSystemWindows = true
        setContentView(rootView)
        val htmlPath = "test2.html"
        var htmlFile = assets.open(htmlPath).bufferedReader().use { it.readText() }
        htmlFile = """<script>
    var data = [
        { title: {'textContent': 'Item 1',style:{},attributes:{}}, image: {attributes:{'src':"https://example.com/image1.jpg"} }},
        { title: {'textContent': 'Item 2',style:{},attributes:{}}, image: {attributes:{'src':"https://example.com/image2.jpg"} }},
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
""".trimIndent()
        val encodeHtml = Base64.encodeToString(htmlFile.toByteArray(), Base64.NO_PADDING)
        Log.d("MainActivity", "HTML file loaded from assets: $htmlPath")
        val htmlOrchestrator = HtmlOrchestrator(this, rootView)
        htmlOrchestrator.render(htmlFile, null)
        Log.d("MainActivity", "HTML rendered in FlexboxLayout")

        //        val webView = WebView(this)
//        setContentView(webView)
//
//        webView.settings.javaScriptEnabled = true
//
//        webView.webViewClient = object : WebViewClient() {
//            override fun onPageStarted(view: WebView?, url: String?, favicon: android.graphics.Bitmap?) {
//                super.onPageStarted(view, url, favicon)
//                Log.d("WebView", "加载开始: ${System.currentTimeMillis()}")
//            }
//
//            override fun onPageFinished(view: WebView?, url: String?) {
//                super.onPageFinished(view, url)
//                Log.d("WebView", "加载结束: ${System.currentTimeMillis()}")
//            }
//        }
//        webView.loadData(encodeHtml, "text/html; charset=UTF-8", "base64")
    }

//    /**
//     * A native method that is implemented by the 'mycrossframe' native library,
//     * which is packaged with this application.
//     */
//    external fun stringFromJNI(): String

    companion object {
        // Used to load the 'mycrossframe' library on application startup.
        init {
            System.loadLibrary("mycrossframe")
        }
    }
}