package fr.frelons.dji

import android.graphics.Bitmap
import android.os.Handler
import android.os.Looper
import dji.common.camera.SettingsDefinitions
import dji.common.error.DJIError
import dji.common.error.DJISDKError
import dji.common.flightcontroller.FlightControllerState
import dji.common.gimbal.Rotation
import dji.common.gimbal.RotationMode
import dji.common.util.CommonCallbacks
import dji.sdk.base.BaseComponent
import dji.sdk.base.BaseProduct
import dji.sdk.products.Aircraft
import dji.sdk.sdkmanager.DJISDKInitEvent
import dji.sdk.sdkmanager.DJISDKManager
import expo.modules.kotlin.Promise
import expo.modules.kotlin.modules.Module
import expo.modules.kotlin.modules.ModuleDefinition
import java.io.File
import java.io.FileOutputStream
import java.util.concurrent.atomic.AtomicBoolean

/**
 * Lecture du drone DJI (Phantom 4 Pro, kit DJI Mobile SDK v4) : enregistrement de la cle de l'appli, connexion a la
 * radiocommande par USB, position / hauteur / cap / vitesses / GPS / batterie 5 fois par seconde, et video (VideoDji).
 * Seules commandes : decollage, atterrissage, retour au point de depart, et leur annulation (fonctions du drone lui-meme,
 * confirmees dans l'appli par un geste). Le pilote garde la main (manches, interrupteur de mode de vol).
 * Photo du nid : camera pointee vers le bas, image de la video gardee sur le telephone, photo sur la carte du drone.
 */
class FrelonsDjiModule : Module() {
  @Volatile private var demarre = false
  @Volatile private var etat = "arrete"
  @Volatile private var message = ""
  @Volatile private var modele = ""
  @Volatile private var batterie = -1
  @Volatile private var dernierEnvoi = 0L
  private var branche: Aircraft? = null
  @Volatile private var dernier: FlightControllerState? = null
  @Volatile private var atterrissageDemande = false
  @Volatile private var tangage: Float? = null   // inclinaison de la caméra (degrés), pour la remettre après la photo
  @Volatile private var photoEnCours = false

  override fun definition() = ModuleDefinition {
    Name("FrelonsDji")
    Events("etat", "telemetrie")

    Function("etat") { mapOf("etat" to etat, "message" to message, "modele" to modele) }
    Function("demarrer") { demarrer() }

    AsyncFunction("decoller") { p: Promise -> decoller(p) }
    AsyncFunction("atterrir") { p: Promise ->
      val fc = branche?.flightController ?: return@AsyncFunction p.reject("DJI", "Drone pas connecté", null)
      atterrissageDemande = true
      fc.startLanding(fin(p, "Atterrissage"))
    }
    AsyncFunction("retourDepart") { p: Promise ->
      val fc = branche?.flightController ?: return@AsyncFunction p.reject("DJI", "Drone pas connecté", null)
      fc.startGoHome(fin(p, "Retour au départ"))
    }
    AsyncFunction("annuler") { p: Promise ->
      val fc = branche?.flightController ?: return@AsyncFunction p.reject("DJI", "Drone pas connecté", null)
      atterrissageDemande = false
      val s = dernier
      if (s?.isGoingHome == true) fc.cancelGoHome(fin(p, "Annulation du retour")) else fc.cancelLanding(fin(p, "Annulation de l'atterrissage"))
    }

    AsyncFunction("photoNid") { chemin: String, p: Promise -> photoNid(chemin, p) }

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

  /** réponse du drone à une commande : promesse tenue, ou rejetée avec le message de DJI */
  private fun fin(p: Promise, quoi: String) = object : CommonCallbacks.CompletionCallback<DJIError> {
    override fun onResult(e: DJIError?) {
      if (e == null) p.resolve(null) else p.reject("DJI", "$quoi refusé par le drone : ${e.description}", null)
    }
  }

  private fun rappel(f: (DJIError?) -> Unit) = object : CommonCallbacks.CompletionCallback<DJIError> {
    override fun onResult(e: DJIError?) { f(e) }
  }
  private fun tourner(a: Aircraft, degres: Float) {
    try {
      a.gimbal?.rotate(Rotation.Builder().mode(RotationMode.ABSOLUTE_ANGLE).pitch(degres).roll(Rotation.NO_ROTATION).yaw(Rotation.NO_ROTATION).time(1.0).build(), rappel { })
    } catch (_: Throwable) {}
  }

  /** Caméra vers le bas, image de la vidéo écrite dans `chemin` (téléphone), photo sur la carte du drone, puis la
   *  caméra revient où elle était. Répond { fichier, carte, erreur } ; rien de tout cela ne touche au vol. */
  private fun photoNid(chemin: String, p: Promise) {
    val a = branche ?: return p.reject("DJI", "Drone pas connecté", null)
    if (photoEnCours) return p.reject("DJI", "Photo déjà en cours", null)
    photoEnCours = true
    val fil = Handler(Looper.getMainLooper())
    val avant = tangage
    tourner(a, -90f)
    fil.postDelayed({
      var fichier: String? = null
      try {
        val image = VideoDji.derniere?.get()?.image()
        if (image != null) {
          FileOutputStream(File(chemin)).use { image.compress(Bitmap.CompressFormat.JPEG, 90, it) }
          fichier = chemin
        }
      } catch (_: Throwable) {}
      val fait = AtomicBoolean(false)                       // réponse de DJI, délai dépassé et exception arrivent sur des fils différents
      val finir = { carte: Boolean, erreur: String? ->
        if (fait.compareAndSet(false, true)) {
          if (avant != null) tourner(a, avant)
          photoEnCours = false
          p.resolve(mapOf("fichier" to fichier, "carte" to carte, "erreur" to erreur))
        }
      }
      val cam = a.camera
      if (cam == null) finir(false, "caméra absente")
      else try {
        cam.setMode(SettingsDefinitions.CameraMode.SHOOT_PHOTO, rappel { e1 ->
          if (e1 != null) finir(false, e1.description)
          else fil.postDelayed({
            try { cam.startShootPhoto(rappel { e2 -> finir(e2 == null, e2?.description) }) } catch (t: Throwable) { finir(false, t.message) }
          }, 600)
        })
        fil.postDelayed({ finir(false, "le drone n'a pas répondu") }, 8000)
      } catch (t: Throwable) { finir(false, t.message) }
    }, 2500)
  }

  private fun decoller(p: Promise) {
    val fc = branche?.flightController ?: return p.reject("DJI", "Drone pas connecté", null)
    val s = dernier ?: return p.reject("DJI", "Pas encore de nouvelles du drone", null)
    if (s.isFlying) return p.reject("DJI", "Le drone vole déjà", null)
    if (!s.isHomeLocationSet || s.satelliteCount < 8)
      return p.reject("DJI", "GPS insuffisant (${s.satelliteCount} satellites, point de départ ${if (s.isHomeLocationSet) "enregistré" else "pas enregistré"}) : attendre", null)
    fc.startTakeoff(fin(p, "Décollage"))
  }

  private fun brancher(p: BaseProduct?) {
    val a = p as? Aircraft ?: return
    if (!a.isConnected) return
    val fc = a.flightController ?: return
    if (branche === a) return
    branche = a
    modele = a.model?.displayName ?: "drone DJI"
    a.battery?.setStateCallback { b -> batterie = b.chargeRemainingInPercent }
    try { a.gimbal?.setStateCallback { g -> tangage = g.attitudeInDegrees.pitch } } catch (_: Throwable) {}
    fc.setStateCallback { s ->
      dernier = s
      // à 0,3 m du sol, le drone demande de confirmer l'atterrissage : déjà confirmé par le geste dans l'appli
      if (atterrissageDemande && s.isLandingConfirmationNeeded) { atterrissageDemande = false; fc.confirmLanding(null) }
      if (!s.isFlying) atterrissageDemande = false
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
        "tangage" to (tangage?.toDouble() ?: Double.NaN),          // inclinaison de la caméra (degrés, négatif vers le bas)
        "vn" to s.velocityX.toDouble(), "ve" to s.velocityY.toDouble(), "vz" to s.velocityZ.toDouble(),
        "sats" to s.satelliteCount,
        "gps" to (s.gpsSignalLevel?.name ?: "NONE"),
        "vol" to s.isFlying,
        "moteurs" to s.areMotorsOn(),
        "mode" to (s.flightModeString ?: ""),
        "retour" to s.isGoingHome,
        "maisonOk" to s.isHomeLocationSet,
        "batt" to batterie,
        "maisonLat" to (maison?.latitude ?: Double.NaN),
        "maisonLon" to (maison?.longitude ?: Double.NaN)
      ))
    }
    publier("connecte", "$modele connecté")
  }
}
