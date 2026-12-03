package fr.frelons.dji

import dji.common.error.DJIError
import dji.common.error.DJISDKError
import dji.sdk.base.BaseComponent
import dji.sdk.base.BaseProduct
import dji.sdk.products.Aircraft
import dji.sdk.sdkmanager.DJISDKInitEvent
import dji.sdk.sdkmanager.DJISDKManager
import expo.modules.kotlin.modules.Module
import expo.modules.kotlin.modules.ModuleDefinition

/**
 * Lecture du drone DJI (Phantom 4 Pro, kit DJI Mobile SDK v4) : enregistrement de la cle de l'appli, connexion a la
 * radiocommande par USB, position / hauteur / cap / vitesses / GPS / batterie 5 fois par seconde, et video (VideoDji).
 * AUCUNE commande de vol ici : le pilote garde la main (etape 2 de docs/DRONE_AUTONOME.md).
 */
class FrelonsDjiModule : Module() {
  @Volatile private var demarre = false
  @Volatile private var etat = "arrete"
  @Volatile private var message = ""
  @Volatile private var modele = ""
  @Volatile private var batterie = -1
  @Volatile private var dernierEnvoi = 0L
  private var branche: Aircraft? = null

  override fun definition() = ModuleDefinition {
    Name("FrelonsDji")
    Events("etat", "telemetrie")

    Function("etat") { mapOf("etat" to etat, "message" to message, "modele" to modele) }
    Function("demarrer") { demarrer() }

    View(VideoDji::class) {}
  }

  private fun publier(e: String, m: String) {
    etat = e; message = m
    sendEvent("etat", mapOf("etat" to e, "message" to m, "modele" to modele))
  }

  private fun demarrer() {
    if (demarre) { publier(etat, message); return }
    Demarrage.erreur?.let { publier("erreur", "Kit DJI non chargé : $it"); return }
    val ctx = appContext.reactContext?.applicationContext
    if (ctx == null) { publier("erreur", "Appli pas prête"); return }
    demarre = true
    publier("enregistrement", "Vérification de la clé DJI (internet nécessaire la première fois)…")
    Thread {
      try {
        DJISDKManager.getInstance().registerApp(ctx, object : DJISDKManager.SDKManagerCallback {
          override fun onRegister(err: DJIError?) {
            if (err == DJISDKError.REGISTRATION_SUCCESS) {
              publier("attente", "Clé DJI acceptée : brancher la radiocommande et allumer le drone")
              DJISDKManager.getInstance().startConnectionToProduct()
            } else {
              demarre = false
              publier("erreur", "Clé DJI refusée : ${err?.description ?: "erreur inconnue"}")
            }
          }
          override fun onProductDisconnect() { branche = null; modele = ""; publier("attente", "Drone déconnecté") }
          override fun onProductConnect(p: BaseProduct?) { brancher(p) }
          override fun onProductChanged(p: BaseProduct?) { brancher(p) }
          override fun onComponentChange(k: BaseProduct.ComponentKey?, a: BaseComponent?, b: BaseComponent?) {
            brancher(DJISDKManager.getInstance().product)
          }
          override fun onInitProcess(e: DJISDKInitEvent?, n: Int) {}
          override fun onDatabaseDownloadProgress(courant: Long, total: Long) {}
        })
      } catch (t: Throwable) {
        demarre = false
        publier("erreur", "Kit DJI indisponible : ${t.message ?: t.javaClass.simpleName}")
      }
    }.start()
  }

  private fun brancher(p: BaseProduct?) {
    val a = p as? Aircraft ?: return
    if (!a.isConnected) return
    val fc = a.flightController ?: return
    if (branche === a) return
    branche = a
    modele = a.model?.displayName ?: "drone DJI"
    a.battery?.setStateCallback { b -> batterie = b.chargeRemainingInPercent }
    fc.setStateCallback { s ->
      val t = System.currentTimeMillis()
      if (t - dernierEnvoi < 200) return@setStateCallback
      dernierEnvoi = t
      val pos = s.aircraftLocation
      val maison = s.homeLocation
      sendEvent("telemetrie", mapOf(
        "t" to t,
        "lat" to (pos?.latitude ?: Double.NaN),
        "lon" to (pos?.longitude ?: Double.NaN),
        "h" to (pos?.altitude?.toDouble() ?: Double.NaN),        // hauteur au-dessus du décollage (m)
        "cap" to (s.attitude?.yaw ?: Double.NaN),                  // degrés, 0 = nord, sens horaire
        "vn" to s.velocityX.toDouble(), "ve" to s.velocityY.toDouble(), "vz" to s.velocityZ.toDouble(),
        "sats" to s.satelliteCount,
        "gps" to (s.gpsSignalLevel?.name ?: "NONE"),
        "vol" to s.isFlying,
        "moteurs" to s.areMotorsOn(),
        "mode" to (s.flightModeString ?: ""),
        "batt" to batterie,
        "maisonLat" to (maison?.latitude ?: Double.NaN),
        "maisonLon" to (maison?.longitude ?: Double.NaN)
      ))
    }
    publier("connecte", "$modele connecté")
  }
}
