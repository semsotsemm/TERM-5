using ResultsAuthenticate;
using ResultsCollection;

public partial class Program
{
    private static async Task Main(string[] args)
    {
        var builder = WebApplication.CreateBuilder(args);

        builder.Services.AddControllersWithViews(); // Маршрутизация по контроллерам, преобразование c#->json-c#, обработка .cshtml
        builder.Services.AddEndpointsApiExplorer(); // Таблица маршрутизации ([uri | method | input])
        builder.Services.AddSwaggerGen(); // Перевод таблицы в json для openapi
        builder.Services.AddTransient<IResultsService, ResultsCollection.Results>();
        builder.Services.AddResultsAuthenticate();


        var app = builder.Build();

        await app.Services.SeedResultsUsersAsync();

        if (!app.Environment.IsDevelopment())
        {
            app.UseExceptionHandler("/Home/Error");
            app.UseHsts();
        }

        app.UseHttpsRedirection();
        app.UseRouting(); // Разбор uri, нахождение контроллера 
        app.UseSwagger();
        app.UseSwaggerUI();

        app.UseAuthentication(); 
        app.UseAuthorization();

        app.MapStaticAssets();

        app.MapControllerRoute(name: "default", pattern: "{controller=Home}/{action=Index}/{id?}").WithStaticAssets();


        app.Run();
    }
}