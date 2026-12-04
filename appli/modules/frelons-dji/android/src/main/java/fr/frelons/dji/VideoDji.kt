package fr.frelons.dji

import android.content.Context
import android.graphics.Bitmap
import android.graphics.SurfaceTexture
import android.view.TextureView
import android.view.ViewGroup
import dji.sdk.camera.VideoFeeder
import dji.sdk.codec.DJICodecManager
import expo.modules.kotlin.AppContext
import expo.modules.kotlin.views.ExpoView
import java.lang.ref.WeakReference

/** Vidéo de la caméra du drone (flux principal), décodée par le kit DJI dans une TextureView. */
class VideoDji(context: Context, appContext: AppContext) : ExpoView(context, appContext), TextureView.SurfaceTextureListener {
  override val shouldUseAndroidLayout = true
  private var codec: DJICodecManager? = null
  private val ecoute = VideoFeeder.VideoDataListener { buf, taille -> codec?.sendDataToDecoder(buf, taille) }

  private val tv = TextureView(context)

  companion object {
    /** dernière vue vidéo créée : la photo du nid en prend une image */
    @Volatile var derniere: WeakReference<VideoDji>? = null
  }

  /** image affichée en ce moment (fil principal seulement) ; null tant que la vidéo n'a rien montré */
  fun image(): Bitmap? = try { if (tv.isAvailable) tv.bitmap else null } catch (_: Throwable) { null }

  init {
    derniere = WeakReference(this)
    tv.surfaceTextureListener = this
    addView(tv, ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT))
  }

  override fun onSurfaceTextureAvailable(st: SurfaceTexture, l: Int, h: Int) {
    try {
      codec = DJICodecManager(context, st, l, h)
      VideoFeeder.getInstance()?.primaryVideoFeed?.addVideoDataListener(ecoute)
    } catch (_: Throwable) { codec = null }
  }

  override fun onSurfaceTextureSizeChanged(st: SurfaceTexture, l: Int, h: Int) {}

  override fun onSurfaceTextureDestroyed(st: SurfaceTexture): Boolean {
    try { VideoFeeder.getInstance()?.primaryVideoFeed?.removeVideoDataListener(ecoute) } catch (_: Throwable) {}
    codec?.cleanSurface(); codec?.destroyCodec(); codec = null
    return false
  }

  override fun onSurfaceTextureUpdated(st: SurfaceTexture) {}
}
