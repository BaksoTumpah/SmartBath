plugins { id("com.android.application"); id("org.jetbrains.kotlin.android") }

val versi = rootProject.file("../version.txt").readText().trim()

android {
    namespace = "id.smartbak.smartbak"
    compileSdk = 35
    defaultConfig {
        applicationId = "id.smartbak.smartbak"   // sama dengan aplikasi lama agar bisa menimpa
        minSdk = 24
        targetSdk = 35
        versionName = versi
        versionCode = (System.getenv("KODE") ?: "1").toInt()
    }
    buildTypes {
        release {
            isMinifyEnabled = true
            isShrinkResources = true
            proguardFiles(getDefaultProguardFile("proguard-android-optimize.txt"))
        }
    }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    kotlinOptions { jvmTarget = "17" }
    lint { checkReleaseBuilds = false }
}

dependencies { implementation("com.google.firebase:firebase-messaging:24.1.0") }
