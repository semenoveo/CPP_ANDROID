package com.cppandroid.app

import android.app.Activity
import android.os.Bundle
import android.widget.TextView

class MainActivity : Activity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)

        // Точка входа в C++: после loadLibrary можно ставить breakpoint в native-lib.cpp.
        val message = nativeMessage()
        findViewById<TextView>(R.id.sample_text).text = message
    }

    private external fun nativeMessage(): String

    companion object {
        init {
            System.loadLibrary("cppandroid")
        }
    }
}
