package top.zhangpy.mycrossframe

import android.util.Log
import androidx.test.platform.app.InstrumentationRegistry
import androidx.test.ext.junit.runners.AndroidJUnit4

import org.junit.Test
import org.junit.runner.RunWith

import org.junit.Assert.*
import top.zhangpy.mycrossframe.core.parser.HtmlParser

/**
 * Instrumented test, which will execute on an Android device.
 *
 * See [testing documentation](http://d.android.com/tools/testing).
 */
@RunWith(AndroidJUnit4::class)
class ExampleInstrumentedTest {
    @Test
    fun useAppContext() {
        // Context of the app under test.
        val appContext = InstrumentationRegistry.getInstrumentation().targetContext
        assertEquals("top.zhangpy.mycrossframe", appContext.packageName)
        Log.d("HtmlParserTest", "Starting HTML parsing test")
        val htmlParser = HtmlParser()
        val html = """
            <!DOCTYPE html>
<html lang="zh">
<head>
    <meta charset="UTF-8">
    <title>性能测试嵌套20层DIV</title>
    <style>
        .nested {
            border: 1px solid #ccc;
            margin: 4px;
            padding: 4px;
            background: #f9f9f9;
        }
        button {
            margin-top: 10px;
        }
    </style>
    <script>
        function onButtonClick() {
            const p = document.getElementById('deepText');
            p.textContent = '按钮已点击！';
            p.style.color = '#007bff';
            console.log('按钮点击，文本已更新');
        }
    </script>
</head>
<body>
<div class="nested">第1层
    <div class="nested">第2层
        <div class="nested">第3层
            <div class="nested">第4层
                <div class="nested">第5层
                    <div class="nested">第6层
                        <div class="nested">第7层
                            <div class="nested">第8层
                                <div class="nested">第9层
                                    <div class="nested">第10层
                                        <div class="nested">第11层
                                            <div class="nested">第12层
                                                <div class="nested">第13层
                                                    <div class="nested">第14层
                                                        <div class="nested">第15层
                                                            <div class="nested">第16层
                                                                <div class="nested">第17层
                                                                    <div class="nested">第18层
                                                                        <div class="nested">第19层
                                                                            <div class="nested">第20层
                                                                                <p id="deepText">这是第20层嵌套</p>
                                                                                <p onclick="onButtonClick()">点击测试</p>
                                                                            </div>
                                                                        </div>
                                                                    </div>
                                                                </div>
                                                            </div>
                                                        </div>
                                                    </div>
                                                </div>
                                            </div>
                                        </div>
                                    </div>
                                </div>
                            </div>
                        </div>
                    </div>
                </div>
            </div>
        </div>
    </div>
</div>
</body>
</html>
        """.trimIndent()
        val result = htmlParser.parseHtml(html)
        Log.d("HtmlParserTest", "Parsed result: $result")
    }
}