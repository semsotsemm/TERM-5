using Microsoft.AspNetCore.Authorization;
using Microsoft.AspNetCore.Mvc;
using ResultsAuthenticate;
using ResultsCollection;

namespace ASPA0010_1.Controllers
{
    public record ValueDto(string? value);
    public record LoginDto(string? login, string? password);

    [ApiController]
    [Route("api/[controller]")]
    public class ResultsController : ControllerBase
    {
        private readonly IResultsService _result;
        private readonly IAuthenticateService _auth;

        public ResultsController(IResultsService result, IAuthenticateService auth)
        {
            _result = result;
            _auth = auth;
        }

        [HttpPost("SignIn")]
        public async Task<IActionResult> SignInUser([FromBody] LoginDto dto)
        {
            if (string.IsNullOrWhiteSpace(dto?.login) || string.IsNullOrWhiteSpace(dto?.password))
            {
                return BadRequest(); 
            }

            bool ok = await _auth.SignInAsync(dto.login, dto.password);
            if (!ok)
            {
                return NotFound(); 
            }

            return Ok("Успешный вход"); 
        }

        [HttpGet("SignOut")]
        [Authorize]
        public async Task<IActionResult> SignOutUser()
        {
            await _auth.SignOutAsync();
            return Ok("Успешный выход"); 
        }

        [HttpGet]
        [Authorize(Roles = "READER")]
        public IActionResult GetAll()
        {
            var data = _result.GetAll();
            if (data.Count == 0)
            {
                return NoContent();
            }
            return Ok(data);
        }

        [HttpGet("{k:int}")]
        [Authorize(Roles = "READER")]
        public IActionResult GetOne(int k)
        {
            string? data = _result.GetOne(k);
            if (data != null)
            {
                return Ok(new { key = k, value = data });
            }
            return NotFound();
        }

        [HttpPost]
        [Authorize(Roles = "WRITER")]
        public IActionResult AddNewElement([FromBody] ValueDto dto)
        {
            if (string.IsNullOrWhiteSpace(dto?.value))
            {
                return BadRequest();
            }

            var created = _result.AddNewElement(dto.value);
            return Created($"/api/Results/{created.Key}", created);
        }

        [HttpPut("{k:int}")]
        [Authorize(Roles = "WRITER")]
        public IActionResult UpdateElement(int k, [FromBody] ValueDto dto)
        {
            if (string.IsNullOrWhiteSpace(dto?.value))
            {
                return BadRequest();
            }

            var updated = _result.UpdateElement(k, dto.value);
            if (updated == null)
            {
                return NotFound();
            }

            return Ok(updated);
        }

        [HttpDelete("{k:int}")]
        [Authorize(Roles = "WRITER")]
        public IActionResult DeleteElement(int k)
        {
            var deleted = _result.DeleteElement(k);
            if (deleted == null)
            {
                return NotFound();
            }

            return Ok(deleted);
        }
    }
}