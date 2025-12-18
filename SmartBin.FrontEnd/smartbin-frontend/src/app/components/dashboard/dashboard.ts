import { Component, OnInit } from '@angular/core';
import { CommonModule } from '@angular/common';
import { Telemetry, TelemetryDto } from '../../services/telemetry';
import { Map } from '../../map/map';

@Component({
  selector: 'app-dashboard',
  standalone: true,
  imports: [CommonModule, Map],
  templateUrl: './dashboard.html',
  styleUrl: './dashboard.css'
})
export class Dashboard implements OnInit {
  latest?: TelemetryDto;

  constructor(private telemetryService: Telemetry) {}

  ngOnInit(): void {
    this.load();
    setInterval(() => this.load(), 10000);
  }

  private load(): void {
    this.telemetryService.getLatest().subscribe({
      next: (t: TelemetryDto) => this.latest = t,
      error: (err: any) => console.error('Error loading telemetry', err)
    });
  }
}
