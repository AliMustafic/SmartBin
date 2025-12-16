# SmartBin

SmartBin je IoT rješenje za pametnu kantu za otpad. Sistem mjeri nivo popunjenosti kante i omogućava praćenje i upravljanje putem web aplikacije.

## Struktura projekta

- `SmartBin.BackEnd` – ASP.NET Core backend API  
- `SmartBin.FrontEnd` – Angular frontend aplikacija  
- `SmartBinDevice` – Arduino / mikro-kontroler kod za merenje nivoa otpada (npr. ultrazvučni senzor)

## Tehnologije

- **Backend:** .NET / ASP.NET Core  
- **Frontend:** Angular  
- **IoT / Device:** Arduino (C/C++), senzor za udaljenost (ultrazvučni), Wi‑Fi modul (npr. ESP8266 / ESP32)  
- **Baza podataka:** (upiši šta koristiš: SQL Server, SQLite, nešto drugo)

## Kako pokrenuti projekat

### 1. Backend (`SmartBin.BackEnd`)

1. Otvori folder `SmartBin.BackEnd` u Visual Studio / VS Code.
2. Podesi connection string u `appsettings.json` (baza podataka).
3. Pokreni API:

```bash
dotnet restore
dotnet run
```

API bi trebao da radi na `https://localhost:5001` ili `http://localhost:5000` (provjeri u outputu).

### 2. Frontend (`SmartBin.FrontEnd`)

1. Uđi u folder:

```bash
cd SmartBin.FrontEnd
```

2. Instaliraj pakete:

```bash
npm install
```

3. Pokreni development server:

```bash
ng serve
```

4. Otvori u browseru: `http://localhost:4200`

Pobrini se da URL backend API‑ja bude podešen u Angular okruženju (`environment.ts`).

### 3. Device (`SmartBinDevice`)

1. Otvori `SmartBinDevice.ino` u Arduino IDE‑u.
2. Podesi:
   - Wi‑Fi SSID i password
   - URL backend API‑ja (endpoint gdje šalje podatke)
3. Uploadaj skicu na uređaj (npr. Arduino/ESP).

## Plan razvoja

- [ ] Dodati autentikaciju korisnika
- [ ] Prikaz istorije popunjenosti kante
- [ ] Notifikacije kada je kanta skoro puna
- [ ] Deployment backend/frontenda na cloud (npr. Azure, Vercel...)

## Autori

- **Ali Mustafić** – SmartBin projekt  
- (dodaj kolege ako radite u timu)