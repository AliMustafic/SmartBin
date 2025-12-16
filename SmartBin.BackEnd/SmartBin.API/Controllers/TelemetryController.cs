using Microsoft.AspNetCore.Mvc;
using SmartBin.API.Models;
using SmartBin.Domain.Entities;

namespace SmartBin.API.Controllers
{
    [ApiController]
    [Route("api/[controller]")]
    public class TelemetryController : ControllerBase
    {
        // drži zadnju telemetriju u memoriji (za demo)
        private static BinTelemetry? _lastTelemetry;

        [HttpPost]
        public IActionResult PostTelemetry([FromBody] BinTelemetryDto dto)
        {
            if (dto == null)
                return BadRequest();

            const double H = 20.0; // visina kante u cm
            var d = dto.DistanceCm;
            var fillPercent = (H - d) / H * 100.0;
            fillPercent = Math.Clamp(fillPercent, 0, 100);

            _lastTelemetry = new BinTelemetry
            {
                DistanceCm = dto.DistanceCm,
                Latitude = dto.Latitude,
                Longitude = dto.Longitude,
                TimestampUtc = DateTime.UtcNow,
                FillPercent = fillPercent   // NOVO polje
            };

            return Ok();
        }

        [HttpGet("latest")]
        public ActionResult<BinTelemetry?> GetLatest()
        {
            if (_lastTelemetry == null)
                return NotFound();

            return Ok(_lastTelemetry);
        }
    }
}
