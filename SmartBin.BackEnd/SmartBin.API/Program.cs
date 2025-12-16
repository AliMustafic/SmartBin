var builder = WebApplication.CreateBuilder(args);

// 1) CORS
builder.Services.AddCors(options =>
{
    options.AddDefaultPolicy(policy =>
        policy
            .AllowAnyOrigin()
            .AllowAnyMethod()
            .AllowAnyHeader());
});

// 2) Controllers + Swagger/OpenAPI
builder.Services.AddControllers();
builder.Services.AddOpenApi();

// 3) URL-ovi
builder.WebHost.UseUrls("http://0.0.0.0:5000", "https://0.0.0.0:7083");

var app = builder.Build();

if (app.Environment.IsDevelopment())
{
    app.MapOpenApi();
}

// 4) Middleware redoslijed
// app.UseHttpsRedirection();  // ostavi komentirano dok ideš na http://localhost:5000

app.UseCors();          // ✅ MORA biti prije UseAuthorization

app.UseAuthorization();

app.MapControllers();

app.Run();
