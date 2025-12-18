import { Component, AfterViewInit, Inject, PLATFORM_ID } from '@angular/core';
import { isPlatformBrowser } from '@angular/common';
import { Telemetry, TelemetryDto } from '../services/telemetry';
import { ReverseGeocodeService } from '../services/reverse-geocode.service';

@Component({
  selector: 'app-map',
  standalone: true,
  imports: [],
  templateUrl: './map.html',
  styleUrl: './map.css',
})
export class Map implements AfterViewInit {

  constructor(
    @Inject(PLATFORM_ID) private platformId: Object,
    private telemetryService: Telemetry,
    private reverseGeocode: ReverseGeocodeService
  ) { }

  async ngAfterViewInit(): Promise<void> {
    if (!isPlatformBrowser(this.platformId)) {
      return;
    }

    const Leaflet = await import('leaflet');
    const L = Leaflet.default ?? Leaflet;

const map = L.map('map').setView([43.3415, 17.8085], 12);

    L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
      maxZoom: 19,
      attribution: '&copy; OpenStreetMap contributors'
    }).addTo(map);

    this.telemetryService.getLatest().subscribe({
      next: (t: TelemetryDto) => {
        console.log('MAP telemetry:', t);

        const lat = t.latitude ?? 43.3374;
        const lng = t.longitude ?? 17.8150;
        const fill = t.fillPercent.toFixed(0);

        let status = 'LOW';
        let color = 'green';

        if (t.fillPercent >= 80) {
          status = 'HIGH';
          color = 'red';
        } else if (t.fillPercent >= 40) {
          status = 'MEDIUM';
          color = 'orange';
        }

        // odabir slike ikone po statusu
        let iconUrl = '/images/green.bin.jpg';
        if (status === 'MEDIUM') {
          iconUrl = '/images/yellow.bin.png';
        } else if (status === 'HIGH') {
          iconUrl = '/images/red.bin.jpg';
        }

        const binIcon = L.icon({
          iconUrl: iconUrl,
          iconSize: [32, 32],
          iconAnchor: [16, 32],
          popupAnchor: [0, -32],
        });

        const mainMarker = L.marker([lat, lng], { icon: binIcon }).addTo(map);

        this.reverseGeocode.getAddress(lat, lng).subscribe(address => {
          mainMarker.bindPopup(
            `<b>Adresa:</b> ${address}<br/>
             <b>Napunjenost:</b> ${fill}%<br/>
             <b>Status:</b> <span style="color:${color}">${status}</span>`
          );
        });

        // ALARM marker kad je HIGH
     if (status === 'HIGH') {
  const alarmIcon = L.icon({
    iconUrl: '/images/alert.png',
    iconSize: [32, 32],
    iconAnchor: [-10, 70],      // tvoje “odvaljeno” – ne diramo
    popupAnchor: [26, -70]       // pomak popupa iznad te tačke
  });

  const alarmMarker = L.marker([lat, lng], { icon: alarmIcon }).addTo(map);

  alarmMarker.bindPopup(
    `<b>Upozorenje:</b> Kanta se približava maksimalnoj napunjenosti.<br/>
     Trenutna napunjenost: ${fill}%.`
  );
}

      },
      error: err => {
        console.error('Error loading telemetry for map', err);

        const fallbackIcon = L.icon({
          iconUrl: '/images/green.bin.jpg',
          iconSize: [32, 32],
          iconAnchor: [16, 32],
          popupAnchor: [0, -32],
        });

        L.marker([43.3374, 17.8150], { icon: fallbackIcon })
          .addTo(map)
          .bindPopup(
            `<b>Adresa:</b> Mostar, Titova 12<br/>
             <b>Napunjenost:</b> n/a (error)`
          );
      }
    });
  }
}
