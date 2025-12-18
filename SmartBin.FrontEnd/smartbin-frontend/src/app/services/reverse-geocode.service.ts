import { Injectable } from '@angular/core';
import { HttpClient } from '@angular/common/http';
import { map, Observable } from 'rxjs';

@Injectable({ providedIn: 'root' })
export class ReverseGeocodeService {
  constructor(private http: HttpClient) {}

  getAddress(lat: number, lon: number): Observable<string> {
  const url =
    `https://nominatim.openstreetmap.org/reverse?format=json` +
    `&lat=${lat}&lon=${lon}&zoom=18&addressdetails=1`;

  return this.http.get<any>(url).pipe(
    map(res => {
      const a = res.address || {};
      const road = a.road || a.pedestrian || '';
      const house = a.house_number ? ` ${a.house_number}` : '';
      const city = a.city || a.town || a.village || '';
      const postcode = a.postcode ? `, ${a.postcode}` : '';
      const country = a.country || '';

      // npr: Gnojnice bb, Mostar (88000), Bosnia and Herzegovina
      return `${road}${house}, ${city}${postcode}${country ? ', ' + country : ''}`
        .trim()
        .replace(/^,\s*/, '');
    })
  );
}

}
