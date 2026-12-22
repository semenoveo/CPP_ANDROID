package com.cppandroid.app.ui

import android.content.Context
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.Path
import android.util.AttributeSet
import android.view.View
import com.cppandroid.app.gnss.HistoryPoint
import com.cppandroid.app.gnss.SatelliteRow
import kotlin.math.max

class SignalHistoryView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null,
) : View(context, attrs) {

    var satellites: List<SatelliteRow> = emptyList()
        set(value) {
            field = value
            invalidate()
        }

    var history: List<HistoryPoint> = emptyList()
        set(value) {
            field = value
            invalidate()
        }

    var selectedKey: Long? = null
        set(value) {
            field = value
            invalidate()
        }

    private val axisPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = 0xFF546E7A.toInt()
        strokeWidth = 2f
    }
    private val textPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = 0xFFECEFF1.toInt()
        textSize = 24f
    }
    private val barPaint = Paint(Paint.ANTI_ALIAS_FLAG)
    private val linePaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = 0xFF80CBC4.toInt()
        strokeWidth = 3f
        style = Paint.Style.STROKE
    }

    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        canvas.drawColor(0xFF102027.toInt())
        val barBottom = height * 0.48f
        drawBars(canvas, barBottom)
        drawHistory(canvas, barBottom + 24f)
    }

    private fun drawBars(canvas: Canvas, bottom: Float) {
        canvas.drawText("C/N₀, дБ-Гц", 16f, 28f, textPaint)
        val top = 40f
        val usable = satellites.filter { it.cn0DbHz != null }
        if (usable.isEmpty()) {
            canvas.drawText("Нет измерений C/N₀", 16f, top + 40f, textPaint)
            return
        }
        val maxCn0 = 50f
        val gap = 8f
        val barWidth = max(8f, (width - 32f) / usable.size - gap)
        usable.forEachIndexed { index, sat ->
            val cn0 = sat.cn0DbHz ?: return@forEachIndexed
            val left = 16f + index * (barWidth + gap)
            val heightRatio = (cn0 / maxCn0).coerceIn(0f, 1f)
            val topBar = bottom - (bottom - top) * heightRatio
            barPaint.color = GnssFormat.color(sat.constellation)
            if (sat.key == selectedKey) {
                barPaint.alpha = 255
            } else {
                barPaint.alpha = 200
            }
            canvas.drawRect(left, topBar, left + barWidth, bottom, barPaint)
        }
        canvas.drawLine(12f, bottom, width - 12f, bottom, axisPaint)
    }

    private fun drawHistory(canvas: Canvas, top: Float) {
        canvas.drawText("История выбранного спутника, 120 с", 16f, top + 24f, textPaint)
        val plotTop = top + 36f
        val plotBottom = height - 24f
        canvas.drawRect(16f, plotTop, width - 16f, plotBottom, axisPaint.apply { style = Paint.Style.STROKE })
        if (history.isEmpty()) {
            canvas.drawText("Выберите спутник", 28f, plotTop + 40f, textPaint)
            return
        }
        val tMax = history.maxOf { it.timestampNs }
        val tMin = tMax - 120_000_000_000L
        val path = Path()
        var started = false
        var previousTs = 0L
        for (point in history) {
            if (point.timestampNs < tMin) continue
            val x = 16f + (width - 32f) * ((point.timestampNs - tMin).toFloat() / 120_000_000_000f)
            val y = plotBottom - (plotBottom - plotTop) * (point.cn0DbHz / 50f).coerceIn(0f, 1f)
            val gap = started && point.timestampNs - previousTs > 2_500_000_000L
            if (!started || gap) {
                path.moveTo(x, y)
                started = true
            } else {
                path.lineTo(x, y)
            }
            previousTs = point.timestampNs
        }
        canvas.drawPath(path, linePaint)
    }
}
