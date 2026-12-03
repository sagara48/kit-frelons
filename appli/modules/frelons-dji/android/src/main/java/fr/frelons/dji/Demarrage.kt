package fr.frelons.dji

import android.app.Application

/** Chargement du kit DJI, à appeler dans Application.attachBaseContext avant tout usage (exigence de DJI).
 *  Un échec ne doit pas empêcher l'appli de démarrer : il est gardé et signalé par l'écran de guidage. */
object Demarrage {
  @Volatile var erreur: String? = null
    private set

  @JvmStatic
  fun installer(app: Application) {
    try {
      com.cySdkyc.clx.Helper.install(app)
    } catch (t: Throwable) {
      erreur = t.message ?: t.javaClass.simpleName
    }
  }
}
