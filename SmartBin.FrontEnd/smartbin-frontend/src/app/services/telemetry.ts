import { Injectable } from '@angular/core';
import { HttpClient } from '@angular/common/http';
import { Observable } from 'rxjs';
import { environment } from '../../environments/environment';

export interface TelemetryDto {
  id: string;
  distanceCm: number;
   fillPercent: number;
  latitude: number | null;
  longitude: number | null;
  timestampUtc: string;
}

@Injectable({
  providedIn: 'root'
})
export class Telemetry {
  private readonly baseUrl = environment.apiBaseUrl;

  constructor(private http: HttpClient) {}

  getLatest(): Observable<TelemetryDto> {
    return this.http.get<TelemetryDto>(`${this.baseUrl}/telemetry/latest`);
  }
}
