namespace SmartBin.Domain.Entities
{
    public class BinTelemetry
    {
        public Guid Id { get; set; } = Guid.NewGuid();

        public double DistanceCm { get; set; }

        public double? Latitude { get; set; }

        public double? Longitude { get; set; }

        public DateTime TimestampUtc { get; set; } = DateTime.UtcNow;
        public double FillPercent { get; set; }
    }
}
