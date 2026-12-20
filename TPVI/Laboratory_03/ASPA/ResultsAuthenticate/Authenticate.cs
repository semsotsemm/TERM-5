using Microsoft.AspNetCore.Http;
using Microsoft.AspNetCore.Identity;
using Microsoft.AspNetCore.Identity.EntityFrameworkCore;
using Microsoft.EntityFrameworkCore;
using Microsoft.Extensions.DependencyInjection;

namespace ResultsAuthenticate
{
    public class AuthDbContext : IdentityDbContext<IdentityUser>
    {
        public AuthDbContext(DbContextOptions<AuthDbContext> options) : base(options) { }
    }

    public interface IAuthenticateService
    {
        Task<bool> SignInAsync(string login, string password);
        Task SignOutAsync();
    }

    public class Authenticate : IAuthenticateService
    {
        private readonly SignInManager<IdentityUser> _signInManager;

        public Authenticate(SignInManager<IdentityUser> signInManager)
        {
            _signInManager = signInManager;
        }

        public async Task<bool> SignInAsync(string login, string password)
        {
            var result = await _signInManager.PasswordSignInAsync(
                login, password, isPersistent: true, lockoutOnFailure: false);
            return result.Succeeded;
        }

        public async Task SignOutAsync()
        {
            await _signInManager.SignOutAsync();
        }
    }

    public static class AuthenticateExtensions
    {
        public static IServiceCollection AddResultsAuthenticate(this IServiceCollection services)
        {
            services.AddDbContext<AuthDbContext>(opt => opt.UseInMemoryDatabase("ResultsAuthDb"));

            services.AddIdentity<IdentityUser, IdentityRole>(opt =>
            {
                opt.Password.RequireDigit = false;
                opt.Password.RequireLowercase = false;
                opt.Password.RequireUppercase = false;
                opt.Password.RequireNonAlphanumeric = false;
                opt.Password.RequiredLength = 4;
            })
            .AddEntityFrameworkStores<AuthDbContext>()
            .AddDefaultTokenProviders();

            services.ConfigureApplicationCookie(opt =>
            {
                opt.Events.OnRedirectToLogin = ctx =>
                {
                    ctx.Response.StatusCode = StatusCodes.Status401Unauthorized;
                    return Task.CompletedTask;
                };
                opt.Events.OnRedirectToAccessDenied = ctx =>
                {
                    ctx.Response.StatusCode = StatusCodes.Status401Unauthorized;
                    return Task.CompletedTask;
                };
            });

            services.AddScoped<IAuthenticateService, Authenticate>();

            return services;
        }

        public static async Task SeedResultsUsersAsync(this IServiceProvider services)
        {
            using var scope = services.CreateScope();
            var roleManager = scope.ServiceProvider.GetRequiredService<RoleManager<IdentityRole>>();
            var userManager = scope.ServiceProvider.GetRequiredService<UserManager<IdentityUser>>();

            foreach (var role in new[] { "READER", "WRITER" })
            {
                if (!await roleManager.RoleExistsAsync(role))
                    await roleManager.CreateAsync(new IdentityRole(role));
            }

            if (await userManager.FindByNameAsync("reader") == null)
            {
                var reader = new IdentityUser { UserName = "reader" };
                await userManager.CreateAsync(reader, "1234");
                await userManager.AddToRoleAsync(reader, "READER");
            }

            if (await userManager.FindByNameAsync("writer") == null)
            {
                var writer = new IdentityUser { UserName = "writer" };
                await userManager.CreateAsync(writer, "1234");
                await userManager.AddToRoleAsync(writer, "WRITER");
            }
        }
    }
}