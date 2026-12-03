package fr.frelons.dji

import android.app.Application

/** Chargement du kit DJI, à appeler dans Application.attachBaseContext avant tout usage (exigence de DJI). */
object Demarrage {
  @JvmStatic
  fun installer(app: Application) {
    com.cySdkyc.clx.Helper.install(app)
  }
}
